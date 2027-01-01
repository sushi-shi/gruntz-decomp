#ifndef SRC_GRUNTZ_GRUNT_H
#define SRC_GRUNTZ_GRUNT_H

#include <rva.h>

#include <DDrawMgr/DynamicMgr.h>
#include <Enums.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/CurPlayer.h>
#include <Gruntz/DoubleVector.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntEntranceMode.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MovingLogic.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialCounter.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/String.h>
#include <Gruntz/Timer.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/WwdGameReg.h>
#include <Ints.h>

#include <stdlib.h>
#include <string.h>

GZ_ENUM_FORWARD(BattlezTask);
GZ_ENUM_FORWARD(EnemyAiType);
GZ_ENUM_FORWARD(GruntAiState);

GZ_ENUM_CONST_BEGIN(GruntDetourLimit)
    GRUNT_DETOUR_MAX_FAILURES = 5
GZ_ENUM_CONST_END(GruntDetourLimit)

class CAni;

class CDirectSoundBuffer;

class CSound;

class CVoiceMgr;

GZ_ENUM_CONST_BEGIN(GruntDirectionGrid)
    GRUNT_DIRECTION_GRID_LOW = 0,
    GRUNT_DIRECTION_GRID_CENTER = 1,
    GRUNT_DIRECTION_GRID_HIGH = 2,
    GRUNT_DIRECTION_GRID_WIDTH = 3
GZ_ENUM_CONST_END(GruntDirectionGrid)

GZ_ENUM_CONST_BEGIN(GruntArrivalAction)
    ARRIVAL_ACTION_NONE = 0,
    ARRIVAL_ACTION_USE_TOOL = 2,
    ARRIVAL_ACTION_USE_TOY = 3
GZ_ENUM_CONST_END(GruntArrivalAction)

struct CGruntDirectionData {
    GZ_ENUM_BEGIN(NameSlot)
        NAME_ATTACK = 0,
        NAME_STRUCK = 1,
        NAME_WALK = 2,
        NAME_IDLE = 3,
        NAME_ITEM = 4,
        NAME_COUNT = 5
    GZ_ENUM_END(NameSlot)

    CString AT(m_names, NAME_COUNT);

    CString& AttackName() {
        return AT(m_names, NAME_ATTACK);
    }
    CString& StruckName() {
        return AT(m_names, NAME_STRUCK);
    }
    CString& WalkName() {
        return AT(m_names, NAME_WALK);
    }
    CString& IdleName() {
        return AT(m_names, NAME_IDLE);
    }
    CString& ItemName() {
        return AT(m_names, NAME_ITEM);
    }

    RECT m_rects[3];

    struct Motion {
        DoubleVector2 m_direction;
        DoubleVector2 m_step;
    } m_motion;

    b32 Save(class CArchiver* ar);

    b32 Load(class CArchiver* ar);
};

GZ_ENUM_BEGIN(GruntAttackPose)
    GRUNT_ATTACK1 = 0,
    GRUNT_ATTACK2 = 1
GZ_ENUM_END(GruntAttackPose)

GZ_ENUM_BEGIN(GruntStruckPose)
    GRUNT_STRUCK1 = 0,
    GRUNT_STRUCK2 = 1
GZ_ENUM_END(GruntStruckPose)

GZ_ENUM_BEGIN(GruntIdlePose)
    GRUNT_IDLE1 = 0,
    GRUNT_IDLE2 = 1,
    GRUNT_IDLE3 = 2,
    GRUNT_IDLE4 = 3,
    GRUNT_IDLE5 = 4
GZ_ENUM_END(GruntIdlePose)

GZ_ENUM_BEGIN(GruntToyPose)
    GRUNT_TOY1 = 0,
    GRUNT_TOY2 = 1,
    GRUNT_TOY_BREAK = 2
GZ_ENUM_END(GruntToyPose)

GZ_ENUM_BEGIN(GruntItemPose)
    GRUNT_ITEM1 = 0,
    GRUNT_ITEM2 = 1
GZ_ENUM_END(GruntItemPose)

// @identity-TODO: GiveItem queues one with m_type 9; only the save code reads it.
struct GruntOrder {
    GruntOrder() {
        memset(this, 0, sizeof(GruntOrder));
    }

    i32 m_type;
    i32 m_arguments[10];
};

class CGrunt : public CMovingLogic, public CWapX {
public:
    static CActReg m_stateMap;
    static void BuildStateMap();
    inline void HideHealthSprite();
    inline void HideStaminaSprite();
    inline void HideToySprite();
    inline void HideToyTimeSprite();
    inline void HideWingzTimeSprite();
    inline void HidePowerupSprite();
    inline void HideSelectedSprite();
    inline void SetToyBreakPose();
    inline void PlayVoiceInView(i32 tag);
    inline void PlayGruntVoiceInView(i32 cue);
    inline PickupType ResolveEquippedToolType(PickupType activePickupType) const;
    inline PickupType GetEquippedToolType() const;
    inline void CancelToolAnimationEffects();
    inline void UnregisterFromBoard(b32 exitedLevel);
    inline void SetBusyAndDeselect();

    PickupType GetPowerupType() const {
        return m_powerupType;
    }
    PickupType GetActivePickupType() const {
        return m_activePickupType;
    }
    PickupType GetSavedToolType() const {
        return m_savedToolType;
    }
    PickupType GetCarriedToyType() const {
        return m_carriedToyType;
    }
    PickupType GetBrickPickupType() const {
        return m_brickPickupType;
    }
    inline void SetBrickPickupType(PickupType brickPickupType);
    inline void SetPendingPickupType(PickupType pendingPickupType);
    i32 GetPlayerIndex() const {
        return m_playerIndex;
    }
    i32 GetUnitIndex() const {
        return m_unitIndex;
    }
    i32 GetStamina() const {
        return m_stamina;
    }
    i32 GetToyTimePercent() const {
        return m_toyTime;
    }
    i32 GetHealth() const {
        return m_health;
    }
    void SetHealth(i32 health) {
        m_health = health;
    }
    b32 IsUnregisteredFromBoard() const {
        return m_unregisteredFromBoard;
    }
    void MarkUnregisteredFromBoard() {
        m_unregisteredFromBoard = true;
    }
    b32 IsSelected() const {
        return m_selected;
    }
    b32 IsBusy() const {
        return m_busy;
    }
    void SetBusy(b32 busy) {
        m_busy = busy;
    }

    b32 IsInCombat() const {
        return m_inCombat;
    }
    b32 IsGuarding() const {
        return m_guarding;
    }
    b32 IsSpawnProtected() const {
        return m_spawnProtectionActive;
    }
    b32 IsEntranceCommitted() const {
        return m_entranceCommitted;
    }

    inline i32 GetScreenTileY() const;
    inline i32 GetScreenTileX() const;
    RVA(0x0000f2f0, 0xc8)
    virtual ~CGrunt() OVERRIDE {
        Term();
    }
    virtual i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x0000f2a0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNT;
    }

    virtual void PreprocessState(char* animationActName) OVERRIDE;

    virtual void ProcessState(u32 id) OVERRIDE;

    virtual void Create() OVERRIDE;
    virtual i32 Bump() OVERRIDE;
    virtual i32 Attack() OVERRIDE;

    virtual void Term() OVERRIDE;
    virtual void Move() OVERRIDE;

    b32 IsAtSavedScreenPos();

    RVA(0x000759e0, 0x18)
    Coord GetFinalDestination() {
        return m_destinationPx;
    }
    void SetDestinationPx(const Coord& pixels) {
        m_destinationPx = pixels;
    }
    void SetDestinationPx(i32 pixelX, i32 pixelY) {
        m_destinationPx.Set(pixelX, pixelY);
    }

    PickupType GetColorIndex() const {
        return m_colorIndex;
    }

    Coord TilePx() {
        return m_tilePx;
    }

    BattlezTask GetBattlezTask() const {
        return m_battlezTask;
    }

    void SetBattlezTask(BattlezTask task) {
        m_battlezTask = task;
    }

    i32 GetRouteBlockedMask() const {
        return m_routeBlockedMask;
    }

    i32 GetRoutePassableMask() const {
        return m_routePassableMask;
    }

    void SetRouteBlockedMask(i32 mask) {
        m_routeBlockedMask = mask;
    }

    void SetRoutePassableMask(i32 mask) {
        m_routePassableMask = mask;
    }

    i32 GetDwell() const {
        return m_dwell;
    }

    void SetDwell(i32 dwell) {
        m_dwell = dwell;
    }

    void ResetDwell() {
        m_dwell = 0;
    }

    i32 GetBattlezTargetPlayerIndex() const {
        return m_battlezTargetPlayerIndex;
    }

    void SetBattlezTargetPlayerIndex(i32 playerIndex) {
        m_battlezTargetPlayerIndex = playerIndex;
    }

    void ResetToSeek();
    void SetAiAttackTarget(CGrunt* target);
    void ResetBlockedMask();
    void ResetToyMovement();

    void SetGuarding(b32 guarding) {
        m_guarding = guarding;
    }
    void SetBlockedMask(i32 mask) {
        m_blockedMask = mask;
    }
    i32 GetBlockedMask() const {
        return m_blockedMask;
    }

    i32 GetPassableMask() const {
        return m_passableMask;
    }
    void RepathToward(CGrunt* target);

    GruntAiState GetAiState() const {
        return m_aiState;
    }

    void SetAiState(GruntAiState state) {
        m_aiState = state;
    }

    PickupType GetDefenderPickupType() const {
        return m_defenderPickupType;
    }

    void SetDefenderPickupType(PickupType type) {
        m_defenderPickupType = type;
    }

    i32 GetDefenderQueuePosition() const {
        return m_defenderQueuePosition;
    }

    void SetDefenderQueuePosition(i32 position) {
        m_defenderQueuePosition = position;
    }

    i32 GetDefenderRadius() const {
        return m_defenderRadius;
    }

    Coord DefenderPosition() const {
        return m_defenderPx;
    }

    void SetDefenderPosition(Coord position) {
        m_defenderPx = position;
    }

    Coord ArrivalCell() {
        return m_arrivalCell;
    }

    void SetArrivalCell(Coord cell) {
        m_arrivalCell = cell;
    }

    POINT ToolTargetTile() {
        return m_toolTargetTile;
    }

    b32 ShowHealthSprite();
    b32 ShowToySprite();
    b32 ShowStaminaSprite();
    b32 ShowToyTimeSprite();
    b32 ShowWingzTimeSprite();
    b32 CreatePowerupSprite(i32 powerupId);
    b32 ShowSelectedSprite();

    void SetAttributes();
    b32 SetMovingDeath();
    void SetAnis(b32 toyMode, b32 mobileToy);

    b32 IsPtInToolAA(i32 x, i32 y);

    void DeletePathList();
    void RecycleHeadCoord();
    b32 IsPtInToyAA(i32 x, i32 y);
    void SetAttackTargetIdentity(i32 playerIndex, i32 unitIndex);
    void SetAttackTargetPx(i32 x, i32 y) {
        m_attackTargetPx.m_x = x;
        m_attackTargetPx.m_y = y;
    }
    b32 AttackGrunt(i32 targetPlayerIndex, i32 targetUnitIndex, i32 targetPxX, i32 targetPxY);
    CGrunt* TryAttackRememberedTarget(b32 requireTargetAtTile);

    b32 UpdateDumbChaser();

    b32 UpdateSmartChaser();
    i32 AttackIdle();

    b32 SetRandomDestination();

    i32 SetFreeze();

    i32 SetUsingItem(i32 tileX, i32 tileY);

    i32 SetExit();

    i32 MovingToy();

    b32 SetToobWaterMode(b32 isWater);

    void ClearWingz();
    b32 SetWingz(b32 enable);

    b32 CastRandomSpell(i32 spellOverride);

    i32 Death();
    i32 Decay();
    i32 UsingItem();

    i32 SetDeath(i32 deathType, i32 killerPlayerIndex);

    b32 SetAcquireItem(
        GZ_ENUM_PARAM(PickupType, i32) type,
        b32 forced,
        i32 helpMessageId,
        unsigned long pickupParam,
        b32 countStats
    );

    b32 LoseItem();

    b32 GiveItem(i32 pickupType, b32 fresh, i32 scrollSpell, b32 defer);

    b32 AcquireTool(GZ_ENUM_PARAM(PickupType, i32) pickupType);

    void FaceTowardTile(i32 tileX, i32 tileY);
    void SnapForward(b32 clearArrivalState);
    b32 SetBombDestination();
    b32
    SetGruntActionTarget(i32 targetPlayerIndex, i32 targetUnitIndex, i32 targetPxX, i32 targetPxY);
    void SnapGrunt(b32 clearArrivalState);
    void SetColor(i32 colorIndex);
    b32 DropTool();

    b32 FindDetour();

    CDirection* GetDirectionTo(CGrunt* other, bool preferDiagonal);

    b32 IntersectsTileObjectAxes();

    b32 SegmentCrossesRect(RECT* r, POINT* e1, POINT* e2);

    PickupType m_activePickupType;
    Coord m_destinationPx;
    Coord m_tilePx;
    Coord m_previousTilePx;
    // @identity-TODO: reserved members in this layout are save-streamed, with
    // some also reset during initialization; no gameplay read identifies their roles.
    i32 m_reserved18c;
    i32 m_toyVariantThreshold;
    PickupType m_brickPickupType;
    PickupType m_carriedToyType;
    PickupType m_savedToolType;
    PickupType m_pendingPickupType;
    i32 m_helpMessageId;
    i32 m_reserved1a8;
    i32 m_reserved1ac;
    i32 m_reserved1b0;
    i32 m_reserved1b4;
    CSprite* m_selectedSprite;
    CSprite* m_toySprite;
    CString m_animSetName;
    CSprite* m_healthSprite;
    CSprite* m_staminaSprite;
    CSprite* m_toyTimeSprite;
    CSprite* m_wingzTimeSprite;
    CSprite* m_powerupSprite;
    b32 m_selected;
    POINT m_reserved1dc;
    b32 m_busy;
    b32 m_betweenTiles;
    i32 m_playerIndex;
    i32 m_unitIndex;
    PickupType m_colorIndex;
    i32 m_savedColorIndex;
    b32 m_entranceCommitted;
    Coord m_attackTarget;
    Coord m_attackTargetPx;
    i32 m_reserved210;
    i32 m_attackPose;
    b32 m_attackWindupActive;
    b32 m_attackQueued;
    b32 m_inCombat;
    b32 m_daFlag;
    b32 m_toyBreakStarted;
    b32 m_bombRunStarting;
    b32 m_actionTargetsGrunt;

    void ClearGruntActionTarget() {
        m_actionTargetsGrunt = false;
    }
    b32 m_toobWaterMode;
    b32 m_wingzEnabled;
    b32 m_freezeDelayDone;
    b32 m_freezeUnfrozen;
    b32 m_idleVariantActive;
    i32 m_blockedMask;
    i32 m_passableMask;
    i32 m_routeBlockedMask;
    i32 m_routePassableMask;
    PickupType m_powerupType;
    b32 m_entranceArmed;

    class CGruntMgr* m_gruntMgr;
    i32 m_selectionClickCount;

    CTimer m_selectionClickResetTimer;
    CTimer m_holdTiming;
    POINT m_arrivalTargetPx;

    RECT m_toolAA;
    RECT m_toolAAHole;

    RECT m_toyAA;
    RECT m_toyAAHole;
    EnemyAiType m_aiType;

    EnemyAiType GetAiType() const {
        return m_aiType;
    }

    void SetAiType(EnemyAiType type) {
        m_aiType = type;
    }
    GruntAiState m_aiState;
    BattlezTask m_battlezTask;
    i32 m_defenderRadius;
    i32 m_defenderQueuePosition;
    PickupType m_defenderPickupType;
    i32 m_battlezTargetPlayerIndex;
    i32 m_dwell;
    Coord m_arrivalCell;
    Coord m_unusedBattleCell; // invalidated with arrival/defender cells; never read
    Coord m_defenderPx;

    CTimer m_arrivalRerollTiming;
    b32 m_hasExtent;

    CPtrList m_coordList;
    CPtrList m_orders;

    POSITION CoordHead() const {
        return m_coordList.GetHeadPosition();
    }
    POSITION CoordTail() const {
        return m_coordList.GetTailPosition();
    }
    i32 CoordCount() const {
        return m_coordList.GetCount();
    }
    b32 CoordsEmpty() const {
        return m_coordList.IsEmpty();
    }
    Coord* GetCoordAt(POSITION position) {
        return static_cast<Coord*>(m_coordList.GetAt(position));
    }
    Coord* GetNextCoord(POSITION& position) {
        return static_cast<Coord*>(m_coordList.GetNext(position));
    }
    Coord* GetHeadCoord() {
        return static_cast<Coord*>(m_coordList.GetAt(CoordHead()));
    }
    Coord* GetTailCoord() {
        return static_cast<Coord*>(m_coordList.GetAt(CoordTail()));
    }
    CPtrList* GetCoordList() {
        return &m_coordList;
    }
    POSITION AddHeadCoord(Coord* coord) {
        return m_coordList.AddHead(coord);
    }
    POSITION AddTailCoord(Coord* coord) {
        return m_coordList.AddTail(coord);
    }
    void AppendCoords(CPtrList& coords) {
        POSITION position = coords.GetHeadPosition();
        while (position != NULL) {
            AddTailCoord(static_cast<Coord*>(coords.GetNext(position)));
        }
    }
    void RemoveCoordAt(POSITION position) {
        m_coordList.RemoveAt(position);
    }
    Coord* RemoveHeadCoord() {
        return static_cast<Coord*>(m_coordList.RemoveHead());
    }
    Coord* RemoveTailCoord() {
        return static_cast<Coord*>(m_coordList.RemoveTail());
    }
    b32 IsDeathAnimationStarted() const {
        return m_deathAnimStarted;
    }

    CGruntDirectionData* DirectionData(CDirection direction) {
        return &m_directionData[3 * direction.m_row + direction.m_column];
    }
    CGruntDirectionData* FacingData() {
        return DirectionData(m_facing);
    }
    GruntOrder* HeadOrder() {
        return m_orders.GetCount() == 0 ? NULL : static_cast<GruntOrder*>(m_orders.GetHead());
    }
    void DeleteHeadOrder() {
        if (m_orders.GetCount() != 0) {
            delete static_cast<GruntOrder*>(m_orders.RemoveHead());
        }
    }

    b32 m_toolConfigured; // set on every tool (re)config; never read
    b32 m_neighborScanEnabled;
    b32 m_tileMoveCommitted;
    GruntDeathType m_deathType;
    b32 m_spawnProtectionActive;
    b32 m_deathAnimStarted;
    b32 m_unregisteredFromBoard;
    i32 m_killerPlayerIndex;
    i32 m_wandSpellOverride;
    i32 m_powerupDuration;
    i32 m_scrollSpell;
    i32 m_activeSpell;
    i32 m_coordRetryCount;
    u32 m_toyTileIndex;
    i32 m_warpstoneAnchorIndex;
    b32 m_enemyDetectVoicePending;

    b32 IsEnemyDetectVoicePending() const {
        return m_enemyDetectVoicePending;
    }

    void SetEnemyDetectVoicePending(b32 pending) {
        m_enemyDetectVoicePending = pending;
    }

    CAni* m_poseWalk;
    CAni* m_poseAttack[2];
    CAni* m_poseAttackIdle;
    CAni* m_poseStruck[2];
    CAni* m_poseIdle[5];
    CAni* m_poseDeath;
    CAni* m_poseToy[3];
    CAni* m_poseItem[2];

    CAni* m_pickupAnimation;
    i32 m_reserved3dc[2];
    POINT m_toolTargetTile;
    i32 m_health;
    i32 m_stamina;
    i32 m_toyTime;
    i32 m_wingzTime;

    double m_moveSpeed;
    double m_movePosX;
    double m_movePosY;
    i32 m_reserved418;
    u32 m_timePerTile;
    b32 m_guarding;
    CDirectSoundBuffer* m_vehicleLoopSound;
    CDirectSoundBuffer* m_powerupLoopSound;
    i32 m_reserved42c;
    i32 m_reserved430;
    i32 m_startingItemId;
    i32 m_recordedFrameTick;
    CDirection m_facing;
    CString m_frameSetName;
    CString m_deathFrameSetName;
    i32 m_arrivalAction;

    i32 GetArrivalAction() const {
        return m_arrivalAction;
    }

    void ClearArrivalAction() {
        m_arrivalAction = ARRIVAL_ACTION_NONE;
    }
    b32 m_pendingTrigger;
    POINT m_pendingTriggerPx;
    b32 m_lowStaminaCued;
    b32 m_guardCommandPending;

    CGruntDirectionData m_directionData[9];

    CTimer m_toyTiming;
    CTimer m_idleDelayTiming;
    CTimer m_idleWindowTiming;
    CTimer m_entranceTiming;
    CTimer m_flashTiming;
    CTimer m_attackTiming;
    CTimer m_combatTiming;
    CTimer m_hudRetireTiming;
    CTimer m_wingzTiming;
    CTimer m_powerupTiming;
    CTimer m_shimmerTiming;
    CTimer m_walkVoiceTiming;
    i32 m_reserved8d0;

    CGrunt() {}
    CGrunt(CDynamic* owner);

    void SetImages(b32 toyMode, b32 mobileToy);
    i32 SetIdle(b32 refreshFrame, b32 chooseIdleVariant, b32 playVoiceCue);

    void FinishCombat() {
        if (m_inCombat != false && m_attackQueued == false) {
            m_busy = false;
            m_attackWindupActive = false;
            m_attackQueued = false;
            m_inCombat = false;
            SetIdle(true, false, false);
        }
    }

    b32 IsArrivalRerollPending() {
        return !m_arrivalRerollTiming.Expired();
    }

    b32 IsAttackWindupActive() const {
        return m_attackWindupActive;
    }

    b32 IsAttackQueued() const {
        return m_attackQueued;
    }

    b32 IsCombatTimeoutExpired() const {
        return m_combatTiming.Expired();
    }

    void ArmCombatTimeout();

    void StartHudRetireTimer();

    void StartHold(u32 durationMs) {
        m_holdTiming.Start(durationMs);
    }

    b32 IsHoldPending() {
        return !m_holdTiming.Expired();
    }

    void ResetArrivalReroll() {
        SetIdle(true, true, false);
        m_arrivalRerollTiming.Clear();
        m_arrivalRerollTiming.Start(GetRandom(29999) + 30000);
    }
    i32 Idle();
    void Deselect();
    i32 SetEnter(i32 mode);
    i32 Enter();

    void StopGrunt(b32 clearArrivalState, b32 recycleRoute);

protected:
    void StartLoopingToySound(const char* key);

public:
    i32 UsingScroll();
    b32 Save(CArchiver* ar);

    b32 Load(CArchiver* ar);
    b32 Select();

protected:
    void StopLoopingToySound();
    void StopLoopingPowerupSound();
    void StartLoopingPowerupSound(const char* key);

public:
    void RestartLoopingSounds();
    void StopAllLoopingSounds();

    b32 CanUseItem();
    Coord* GetNextTile(Coord* out);
    void CalcSpeed(double dt);
    i32 SetAttackIdle();

    void TurnToFace(i32 x, i32 y);
    void SetDirection(i32 unused, CDirection facing);
    void OnClicked(b32 isOwnedByLocalPlayer);
    b32 UpdatePostGuard();
    i32 UsingBomb();

    b32 HandleCombatContact(
        i32 otherPxX,
        i32 otherPxY,
        b32 isAttacker,
        i32 otherPlayerIndex,
        i32 otherUnitIndex
    );

    b32 OnStruck(
        GZ_ENUM_PARAM(PickupType, i32) attackKind,
        i32 struckPose,
        i32 srcPlayerIndex,
        i32 srcUnitIndex,
        i32 srcPxX,
        i32 srcPxY,
        b32 fromProjectile,
        GZ_ENUM_PARAM(PickupType, i32) attackerPowerupType
    );

    i32 SetUsingToy(b32 walking, b32 commit);

    b32 SetFinalDestination(
        Coord targetPx,
        i32 arrivalAction,
        i32 blockedMask,
        b32 clearEndpointFlags,
        i32 extraPassableMask
    );
    b32 SetCurrentDestination();
    inline void AdvanceAlongFacing();
    b32 Teleport(i32 tileX, i32 tileY, b32 useSecretColor, b32 spawnWormhole);

    b32 FinishActiveAction();

    void ApplyPendingPickup();
    inline b32 ApplyPendingBrick();

    i32 SetMoving();

    b32 AcquireItem();

    i32 Exit();

    b32 SnapBack(b32 clearArrivalState = false);

    void SettleTubeMove();
    void SettleKnockback();
    bool SettleActiveKnockback();

    b32 ThrowProjectile(i32 targetPxX, i32 targetPxY);

    i32 SetAttack(i32 targetPlayerIndex, i32 targetUnitIndex);

    i32 StartRangedAttackAnimation();

    b32 GruntInRadius(i32 playerIndex, i32 unitIndex);

    b32 UpdateToyThief();

    i32 MovingDeath();

    i32 Freeze();

    b32 UpdateBombz();

    b32 UpdateScrollz();

    b32 UpdateWandz();

    b32 UpdateObjectGuard();

    b32 UpdateTimeBombz();

    b32 UpdateGauntletz();
    b32 UpdateToolThief();
    b32 StepHitAndRunnerBehavior();
    b32 UpdateBrickz();
    b32 UpdateGooberz();
    b32 UpdateShovelz();

    i32 StartBombGruntRun();

    virtual void PostprocessState(char* name) OVERRIDE;

    i32 UsingToy();
    i32 Moving();
    i32 Struck();
    i32 MovingStruck();
    i32 FinishToobMoveAnimation();

    i32 SetStruck(
        i32 attackKind,
        i32 struckPose,
        i32 srcPlayerIndex,
        i32 srcUnitIndex,
        i32 srcPxX,
        i32 srcPxY,
        b32 fromProjectile,
        i32 attackerPowerupType
    );

    b32 MoveToTile(
        i32 col,
        i32 row,
        i32 arrivalAction,
        i32 blockedMask,
        b32 clearEndpointFlags,
        i32 extraPassableMask
    );
    b32 MoveToTile(
        Coord tile,
        i32 arrivalAction,
        i32 blockedMask,
        b32 clearEndpointFlags,
        i32 extraPassableMask
    ) {
        return MoveToTile(
            tile.m_x,
            tile.m_y,
            arrivalAction,
            blockedMask,
            clearEndpointFlags,
            extraPassableMask
        );
    }
    inline i32 GetSquaredTileDistance(CGrunt* other);

    b32 AcquireToy(GZ_ENUM_PARAM(PickupType, i32) toyType);

    b32 Init(
        class CGruntMgr* board,
        i32 playerIndex,
        i32 unitIndex,
        i32 colorIndex,
        i32 typeKind,
        i32 carriedToyType,
        i32 aiType,
        i32 defenderRadiusMinusOne,
        i32 defenderQueuePosition,
        i32 defenderPickupType,
        RECT* span,
        i32 entranceMode
    );
    b32 UpdateDefender();
};

#define STOP_GRUNT_LOOP_SOUNDS                                                                     \
    StopLoopingToySound();                                                                         \
    StopLoopingPowerupSound()

#endif // SRC_GRUNTZ_GRUNT_H
