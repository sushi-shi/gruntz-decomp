#ifndef SRC_GRUNTZ_GRUNT_H
#define SRC_GRUNTZ_GRUNT_H

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <Enums.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/DoubleVector.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GruntAiState.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntEntranceMode.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntPaletteTable.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/ObjectCoordInline.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialCounter.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SpellId.h>
#include <Gruntz/String.h>
#include <Gruntz/Timer.h>
#include <Gruntz/UnsetCoord.h>
#include <Gruntz/WwdGameReg.h>
#include <Ints.h>
#include <Logic/MovingLogic.h>
#include <Logic/UserLogic.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/DynamicMgr.h>

#include <stdlib.h>
#include <string.h>

GZ_ENUM_FORWARD(BattlezTask);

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

GZ_ENUM_CONST_BEGIN(GruntHitExtents)
    GRUNT_PICK_HALF_PX = 15,
    GRUNT_BODY_HALF_PX = 7
GZ_ENUM_CONST_END(GruntHitExtents)

GZ_ENUM_CONST_BEGIN(GruntArrivalAction)
    ARRIVAL_ACTION_NONE = 0,
    ARRIVAL_ACTION_USE_TOOL = 2,
    ARRIVAL_ACTION_USE_TOY = 3
GZ_ENUM_CONST_END(GruntArrivalAction)

GZ_ENUM_CONST_BEGIN(ArrivalFlagsPreset)
    BLOCKED_MASK_OWN = -1,
    BLOCKED_MASK_PLAYER =
        IDX(CELL_FLAG_SOLID | CELL_FLAG_WATER | CELL_FLAG_WATER_EDGE | CELL_FLAG_PYRAMID_UP),
    BLOCKED_MASK_PLAYER_QUESTZ = BLOCKED_MASK_PLAYER | IDX(CELL_FLAG_EXIT_AREA),
    BLOCKED_MASK_BATTLEZ = BLOCKED_MASK_PLAYER | IDX(CELL_FLAG_DEATH | CELL_FLAG_ARROW),
    BLOCKED_MASK_ENEMY = BLOCKED_MASK_BATTLEZ
                         | IDX(CELL_FLAG_SPIKEZ | CELL_FLAG_STATIC_HAZARD | CELL_FLAG_ROLLINGBALL),
    BLOCKED_MASK_GUARD =
        IDX(CELL_FLAG_DEATH | CELL_FLAG_SPIKEZ | CELL_FLAG_OBJECT | CELL_FLAG_STATIC_HAZARD
            | CELL_FLAG_ROLLINGBALL)
GZ_ENUM_CONST_END(ArrivalFlagsPreset)

// Cells a grunt can be pushed or carried into although it would not walk there.
GZ_ENUM_CONST_BEGIN(PassableFlagsPreset)
    PASSABLE_FLAGS_INVOLUNTARY =
        IDX(CELL_FLAG_DEATH | CELL_FLAG_ARROW | CELL_FLAG_SPIKEZ | CELL_FLAG_STATIC_HAZARD
            | CELL_FLAG_ROLLINGBALL)
GZ_ENUM_CONST_END(PassableFlagsPreset)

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

// @identity-TODO: our name. A computer player's grunt that gets a goober has its orders replaced
// by one of type 9, and only Save and Load read the list. What the types and the ten numbers
// mean is not known.
struct GruntOrder {
    GruntOrder() {
        memset(this, 0, sizeof(GruntOrder));
    }

    i32 m_type;
    i32 m_arguments[10];
};

#define LOGIC_GRUNT 1000

class CGrunt : public CMovingLogic, public CWapX {
public:
    class CDirectionInfo {
    public:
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

    CGrunt() {}
    CGrunt(CDynamic* owner);

    static CActReg m_stateMap;
    static void BuildStateMap();
    void HideHealthSprite() {
        if (m_healthSprite != NULL) {
            m_healthSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            m_healthSprite = NULL;
        }
    }
    void HideStaminaSprite() {
        if (m_staminaSprite != NULL) {
            m_staminaSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            m_staminaSprite = NULL;
        }
    }
    void HideToySprite() {
        if (m_toySprite != NULL) {
            m_toySprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            m_toySprite = NULL;
        }
    }
    void HideToyTimeSprite() {
        if (m_toyTimeSprite != NULL) {
            m_toyTimeSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            m_toyTimeSprite = NULL;
        }
    }
    void HideWingzTimeSprite() {
        if (m_wingzTimeSprite != NULL) {
            m_wingzTimeSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            m_wingzTimeSprite = NULL;
        }
    }
    void HidePowerupSprite() {
        if (m_powerupSprite != NULL) {
            m_powerupSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            m_powerupSprite = NULL;
        }
    }
    void HideSelectedSprite() {
        if (m_selectedSprite != NULL) {
            m_selectedSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            m_selectedSprite = NULL;
        }
    }
    void SetToyBreakPose() {
        SetAni(AT(m_poseToy, GRUNT_TOY_BREAK), false);
        DECLARE_FIRST_ANIMATION_FRAME(frame, animation, record)
        char* name = m_frameSetName.GetBuffer(0);
        m_wwdObject->SetImageFrameByName(name, frame);
    }
    inline void PlayVoiceInView(i32 tag);
    inline void PlayGruntVoiceInView(i32 cue);
    PickupType ResolveEquippedToolType(PickupType activePickupType) const {
        PickupType pickup = activePickupType;
        if (activePickupType > PICKUP_TOOLZ_LAST) {
            pickup = m_savedToolType;
        }
        return pickup;
    }
    PickupType GetEquippedToolType() const {
        PickupType pickup = m_activePickupType;
        if (pickup > PICKUP_TOOLZ_LAST) {
            pickup = m_savedToolType;
        }
        return pickup;
    }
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
    void SetBrickPickupType(PickupType brickPickupType) {
        m_brickPickupType = brickPickupType;
    }
    void SetPendingPickupType(PickupType pendingPickupType) {
        m_pendingPickupType = pendingPickupType;
    }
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
    void SetAttackQueued(b32 attackQueued) {
        m_attackQueued = attackQueued;
    }
    i32 GetWingzTimePercent() const {
        return m_wingzTime;
    }
    b32 IsNeighborScanEnabled() const {
        return m_neighborScanEnabled;
    }
    void SetNeighborScanEnabled(b32 neighborScanEnabled) {
        m_neighborScanEnabled = neighborScanEnabled;
    }
    i32 GetWarpstoneAnchorIndex() const {
        return m_warpstoneAnchorIndex;
    }
    void SetWarpstoneAnchorIndex(i32 warpstoneAnchorIndex) {
        m_warpstoneAnchorIndex = warpstoneAnchorIndex;
    }
    SpellId GetScrollSpell() const {
        return m_scrollSpell;
    }
    void SetAttackWindupActive(b32 attackWindupActive) {
        m_attackWindupActive = attackWindupActive;
    }
    void SetInCombat(b32 inCombat) {
        m_inCombat = inCombat;
    }
    b32 IsBetweenTiles() const {
        return m_betweenTiles;
    }
    i32 GetSavedColorIndex() const {
        return m_savedColorIndex;
    }
    void SetSavedColorIndex(i32 savedColorIndex) {
        m_savedColorIndex = savedColorIndex;
    }
    b32 GetDaFlag() const {
        return m_daFlag;
    }
    void SetGuardCommandPending(b32 guardCommandPending) {
        m_guardCommandPending = guardCommandPending;
    }
    b32 IsInToobWaterMode() const {
        return m_toobWaterMode;
    }

    b32 IsSpawnProtected() const {
        return m_spawnProtectionActive;
    }
    b32 IsEntranceCommitted() const {
        return m_entranceCommitted;
    }

    i32 GetScreenTileY() const {
        return m_object->GetScreenY() >> TILE_SHIFT_PX;
    }
    i32 GetScreenTileX() const {
        return m_object->GetScreenX() >> TILE_SHIFT_PX;
    }
    RVA(0x0000f2f0, 0xc8)
    virtual ~CGrunt() OVERRIDE {
        Term();
    }
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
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

    RVA(0x00029a50, 0x15)
    CPoint GetPos() {
        i32 x = GetSpriteObject()->GetScreenX();
        i32 y = GetSpriteObject()->GetScreenY();
        return CPoint(x, y);
    }

    RVA(0x00029a80, 0x29)
    b32 IsAtSavedScreenPos() {
        return m_object->m_screenX == m_tilePx.x && m_object->m_screenY == m_tilePx.y;
    }

    RVA(0x00031c70, 0x1d)
    CPoint GetCurLocation() {
        CPoint location = GetPos();
        ScreenTile(&location);
        return location;
    }

    CPoint GetLocation() {
        return GetPos();
    }

    CPoint GetScreenTile() {
        i32 x = m_object->m_screenX;
        i32 y = m_object->m_screenY;
        CPoint tile(x, y);
        ScreenTile(&tile);
        return tile;
    }

    CPoint RandomExtentPoint(i32& spanX, i32& spanY) {
        CDynamic* object = m_object;
        spanX = abs(object->m_moveRect.right - object->m_moveRect.left);
        spanY = abs(object->m_moveRect.bottom - object->m_moveRect.top);
        CPoint point(object->m_moveRect.left, object->m_moveRect.top);
        if (spanX != 0) {
            point.x += rand() % spanX;
        }
        if (spanY != 0) {
            point.y += rand() % spanY;
        }
        return point;
    }

    RVA(0x000759e0, 0x18)
    CPoint GetFinalDestination() {
        return m_destinationPx;
    }
    void SetDestinationPx(const CPoint& pixels) {
        m_destinationPx = pixels;
    }
    void SetDestinationPx(i32 pixelX, i32 pixelY) {
        m_destinationPx.x = pixelX;
        m_destinationPx.y = pixelY;
    }

    ColorTint GetColorIndex() const {
        return m_colorIndex;
    }

    CPoint TilePx() {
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

    void AddDwell(i32 elapsedMs) {
        m_dwell += elapsedMs;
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

    void ResetToSeek() {
        SetAiState(AISTATE_SEEK);
        UNSET_COORD(m_arrivalCell);
    }
    void SetAiAttackTarget(CGrunt* target) {
        SetArrivalCell(CPoint(target->GetPlayerIndex(), target->GetUnitIndex()));
        SetAiState(AISTATE_ATTACK);
        ResetDwell();
    }
    void ResetBlockedMask() {
        if (m_aiType == AI_NONE) {
            m_blockedMask = BLOCKED_MASK_PLAYER;
        } else if (m_aiType == AI_BATTLEZ_PATH) {
            m_blockedMask = BLOCKED_MASK_BATTLEZ;
        } else {
            m_blockedMask = BLOCKED_MASK_ENEMY;
        }
    }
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
    void RepathToward(CGrunt* target) {
        if (static_cast<u32>(GetDwell()) > DWELL_REPATH_MS) {
            SetFinalDestination(target->m_tilePx, ARRIVAL_ACTION_NONE, m_blockedMask, true, 0);
            ResetDwell();
        }
    }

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

    CPoint DefenderPosition() const {
        return m_defenderPx;
    }

    void SetDefenderPosition(CPoint position) {
        m_defenderPx = position;
    }

    CPoint ArrivalCell() {
        return m_arrivalCell;
    }

    void SetArrivalCell(CPoint cell) {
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

    RVA(0x000343f0, 0x47)
    void DeletePathList() {
        if (CoordsEmpty()) {
            return;
        }
        POSITION n = CoordHead();
        while (n != NULL) {
            CPoint* coord = static_cast<CPoint*>(m_coordList.GetNext(n));
            if (coord != NULL) {
                g_coordPool.Push(coord);
            }
        }
        m_coordList.RemoveAll();
    }
    void RecycleHeadCoord() {
        CPoint* coord = RemoveHeadCoord();
        g_coordPool.Push(coord);
    }
    b32 IsPtInToyAA(i32 x, i32 y);
    void SetAttackTargetIdentity(i32 playerIndex, i32 unitIndex) {
        m_attackTarget = CPoint(playerIndex, unitIndex);
    }
    void SetAttackTargetPx(i32 x, i32 y) {
        m_attackTargetPx.x = x;
        m_attackTargetPx.y = y;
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

    void ClearWingz() {
        m_wingzEnabled = false;
        m_wingzTiming.Stop();
        HideWingzTimeSprite();
    }
    b32 SetWingz(b32 enable);

    b32 CastRandomSpell(i32 spellOverride);

    i32 Death();
    i32 Decay();
    i32 UsingItem();

    i32 SetDeath(i32 deathType, i32 killerPlayerIndex);

    b32 SetAcquireItem(
        i32 type,
        b32 forced,
        i32 helpMessageId,
        unsigned long pickupParam,
        b32 countStats
    );

    b32 LoseItem();

    b32 GiveItem(i32 pickupType, b32 fresh, i32 scrollSpell, b32 defer);

    b32 AcquireTool(i32 pickupType);

    void FaceTowardTile(i32 tileX, i32 tileY);
    void SnapForward(b32 clearArrivalState);
    b32 SetBombDestination();
    b32
    SetGruntActionTarget(i32 targetPlayerIndex, i32 targetUnitIndex, i32 targetPxX, i32 targetPxY);
    void SnapGrunt(b32 clearArrivalState);
    void SetColor(i32 colorIndex);
    b32 DropTool();

    b32 FindAltPath();

    CDirection* GetDirectionTo(CGrunt* other, bool preferDiagonal);

    b32 IntersectsTileObjectAxes();

    b32 SegmentCrossesRect(RECT* r, POINT* e1, POINT* e2);

    PickupType m_activePickupType;
    CPoint m_destinationPx;
    CPoint m_tilePx;
    CPoint m_previousTilePx;
    i32 m_unusedAttribute1;
    i32 m_toyVariantThreshold;
    PickupType m_brickPickupType;
    PickupType m_carriedToyType;
    PickupType m_savedToolType;
    PickupType m_pendingPickupType;
    i32 m_helpMessageId;
    i32 m_unusedSaved1;
    i32 m_unusedSaved2;
    i32 m_unusedSaved3;
    i32 m_unusedSaved4;
    CSprite* m_selectedSprite;
    CSprite* m_toySprite;
    CString m_animSetName;
    CSprite* m_healthSprite;
    CSprite* m_staminaSprite;
    CSprite* m_toyTimeSprite;
    CSprite* m_wingzTimeSprite;
    CSprite* m_powerupSprite;
    b32 m_selected;
    POINT m_unusedPx;
    b32 m_busy;
    b32 m_betweenTiles;
    i32 m_playerIndex;
    i32 m_unitIndex;
    ColorTint m_colorIndex;
    i32 m_savedColorIndex;
    b32 m_entranceCommitted;
    CPoint m_attackTarget;
    CPoint m_attackTargetPx;
    i32 m_unusedStep;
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
    CPoint m_arrivalCell;
    CPoint m_unusedBattleCell; // invalidated with arrival/defender cells; never read
    CPoint m_defenderPx;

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
    CPoint* GetCoordAt(POSITION position) {
        return static_cast<CPoint*>(m_coordList.GetAt(position));
    }
    CPoint* GetNextCoord(POSITION& position) {
        return static_cast<CPoint*>(m_coordList.GetNext(position));
    }
    CPoint* GetHeadCoord() {
        return static_cast<CPoint*>(m_coordList.GetAt(CoordHead()));
    }
    CPoint* GetTailCoord() {
        return static_cast<CPoint*>(m_coordList.GetAt(CoordTail()));
    }
    CPtrList* GetCoordList() {
        return &m_coordList;
    }
    POSITION AddHeadCoord(CPoint* coord) {
        return m_coordList.AddHead(coord);
    }
    POSITION AddTailCoord(CPoint* coord) {
        return m_coordList.AddTail(coord);
    }
    void AppendCoords(CPtrList& coords) {
        POSITION position = coords.GetHeadPosition();
        while (position != NULL) {
            AddTailCoord(static_cast<CPoint*>(coords.GetNext(position)));
        }
    }
    void RemoveCoordAt(POSITION position) {
        m_coordList.RemoveAt(position);
    }
    CPoint* RemoveHeadCoord() {
        return static_cast<CPoint*>(m_coordList.RemoveHead());
    }
    CPoint* RemoveTailCoord() {
        return static_cast<CPoint*>(m_coordList.RemoveTail());
    }
    b32 IsDeathAnimationStarted() const {
        return m_deathAnimStarted;
    }

    CDirectionInfo* DirectionInfo(CDirection direction) {
        return &m_directionInfo[GRUNT_DIRECTION_GRID_WIDTH * direction.m_row + direction.m_column];
    }
    CDirectionInfo* FacingInfo() {
        return DirectionInfo(m_facing);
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
    SpellId m_wandSpellOverride;
    i32 m_powerupDuration;
    SpellId m_scrollSpell;
    SpellId m_activeSpell;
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
    i32 m_unusedSavedPair[2];
    POINT m_toolTargetTile;
    i32 m_health;
    i32 m_stamina;
    i32 m_toyTime;
    i32 m_wingzTime;

    double m_moveSpeed;
    double m_movePosX;
    double m_movePosY;
    i32 m_unusedAttribute2;
    u32 m_timePerTile;
    b32 m_guarding;
    CDirectSoundBuffer* m_vehicleLoopSound;
    CDirectSoundBuffer* m_powerupLoopSound;
    i32 m_unusedSound1;
    i32 m_unusedSound2;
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

    CDirectionInfo m_directionInfo[9];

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
    i32 m_unusedSaved5;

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

    void ArmCombatTimeout() {
        m_combatTiming.Start(g_ButeMgr.GetDword("Grunt", "CombatTimeout", 0x1388));
    }

    void StartHudRetireTimer() {
        m_hudRetireTiming.Start(g_ButeMgr.GetDword("Grunt", "CombatTimeout", 0x1388));
    }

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
    POINT GetNextTile();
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
        i32 attackKind,
        i32 struckPose,
        i32 srcPlayerIndex,
        i32 srcUnitIndex,
        i32 srcPxX,
        i32 srcPxY,
        b32 fromProjectile,
        i32 attackerPowerupType
    );

    i32 SetUsingToy(b32 walking, b32 commit);

    b32 SetFinalDestination(
        POINT targetPx,
        i32 arrivalAction,
        i32 blockedMask,
        b32 clearEndpointFlags,
        i32 extraPassableMask
    );
    b32 SetCurrentDestination();
    void AdvanceAlongFacing() {
        double dirX = FacingInfo()->m_motion.m_direction.m_x;
        double dirY = FacingInfo()->m_motion.m_direction.m_y;
        m_movePosX = static_cast<double>(g_frameDelta) * dirX * m_moveSpeed + m_movePosX;
        m_movePosY = static_cast<double>(g_frameDelta) * dirY * m_moveSpeed + m_movePosY;
        i32 x = static_cast<i32>(FacingInfo()->m_motion.m_step.m_x + m_movePosX);
        i32 y = static_cast<i32>(FacingInfo()->m_motion.m_step.m_y + m_movePosY);
        if (dirX > 0.0) {
            CLAMP_UPPER_INPLACE(x, m_tilePx.x);
        } else if (dirX < 0.0 && x < m_tilePx.x) {
            x = m_tilePx.x;
        }
        if (dirY > 0.0) {
            CLAMP_UPPER_INPLACE(y, m_tilePx.y);
        } else if (dirY < 0.0 && y < m_tilePx.y) {
            y = m_tilePx.y;
        }
        m_object->m_screenX = x;
        m_object->m_screenY = y;
    }
    b32 Teleport(i32 tileX, i32 tileY, b32 useSecretColor, b32 spawnWormhole);

    b32 FinishActiveAction();

    void ApplyPendingPickup() {
        PickupType mode = m_pendingPickupType;
        if (mode >= PICKUP_POWERUPZ_FIRST) {
            GiveItem(mode, true, 0, true);
            m_pendingPickupType = PICKUP_INVALID;
            m_helpMessageId = 0;
            return;
        }
        if (mode >= PICKUP_BRICKZ_FIRST) {
            ApplyPendingBrick();
            return;
        }
        if (mode >= PICKUP_TOYZ_FIRST) {
            AcquireToy(IDX(mode));
            return;
        }
        GiveItem(mode, true, 0, true);
        m_pendingPickupType = PICKUP_INVALID;
    }
    b32 ApplyPendingBrick() {
        if (m_pendingPickupType < PICKUP_BRICKZ_FIRST) {
            return false;
        }
        m_brickPickupType = m_pendingPickupType;
        m_pendingPickupType = PICKUP_INVALID;
        return true;
    }

    i32 SetMoving();

    b32 AcquireItem();

    i32 Exit();

    b32 SnapBack(b32 clearArrivalState = false);

    void SettleTubeMove() {
        CPoint center = ScreenPos(m_object);
        CPoint saved = TilePx();
        center.x = (center.x & ~TILE_MASK_PX) + TILE_HALF_PX;
        center.y = (center.y & ~TILE_MASK_PX) + TILE_HALF_PX;
        b32 redo = true;
        if (center.x != saved.x || center.y != saved.y) {
            if (SnapBack(true)) {
                m_toobWaterMode = (m_toobWaterMode == false);
                redo = false;
            }
        }
        SnapForward(true);
        if (redo) {
            SET_ANIMATION_ACT("D");
            SetToobWaterMode(m_toobWaterMode);
        }
    }
    void SettleKnockback();

    b32 ThrowProjectile(i32 targetPxX, i32 targetPxY);

    i32 SetAttack(i32 targetPlayerIndex, i32 targetUnitIndex);

    i32 SetProjectile();

    b32 IsEnemyInDefendRadius(i32 playerIndex, i32 unitIndex);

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
    b32 UpdateCheapChaser();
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
        CPoint tile,
        i32 arrivalAction,
        i32 blockedMask,
        b32 clearEndpointFlags,
        i32 extraPassableMask
    ) {
        return MoveToTile(
            tile.x,
            tile.y,
            arrivalAction,
            blockedMask,
            clearEndpointFlags,
            extraPassableMask
        );
    }
    i32 GetSquaredTileDistance(CGrunt* other) {
        CPoint from = GetCurLocation();
        CPoint to = other->GetCurLocation();
        i32 dx = abs(to.x - from.x);
        i32 dy = abs(to.y - from.y);
        return dx * dx + dy * dy;
    }

    b32 AcquireToy(i32 toyType);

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

i32 Grunt(CDynamic*);

#endif // SRC_GRUNTZ_GRUNT_H
