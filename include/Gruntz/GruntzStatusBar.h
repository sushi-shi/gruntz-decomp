#ifndef GRUNTZ_CGRUNTZSTATUSBAR_H
#define GRUNTZ_CGRUNTZSTATUSBAR_H

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <Enums.h>
#include <Gruntz/ClockInterval.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/DestructWarningState.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameTabContent.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SbiBeltPhase.h>
#include <Gruntz/SbiConfig.h>
#include <Gruntz/SbiFallingItemState.h>
#include <Gruntz/SbiHlRowState.h>
#include <Gruntz/SbiMachineState.h>
#include <Gruntz/SbiMenuItemState.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/StatusBarHighlightRow.h>
#include <Gruntz/StatusBarItem.h>
#include <Gruntz/StatusBarTab.h>
#include <Gruntz/StatusSampleMode.h>
#include <Gruntz/TriggerGridDimensions.h>
#include <Gruntz/WarpStoneFragment.h>
#include <Ints.h>
#include <MakeRect.h>

class CSBI_ImageSet;
class CSBI_WellGoo;
class CFlyingWarpStone;
class CSBI_MenuItem;
class CSBI_GruntMachine;
class CDirectSoundBuffer;
GZ_ENUM_BEGIN(GruntOvenSlotState)
    GRUNT_OVEN_EMPTY = 0,
    GRUNT_OVEN_COOKING = 1,
    GRUNT_OVEN_READY = 2
GZ_ENUM_END(GruntOvenSlotState)

struct GruntOvenSlot {
    GruntOvenSlotState m_state;
    i32 m_frameIndex;
    CTimer m_cookingClock;
};

// @identity-TODO: original record spelling is unavailable.
struct StatusBarResourceSlot {
    RVA(0x000c86d0, 0x11)
    StatusBarResourceSlot() {}

    i32 m_state;

    union {
        i32 m_value;
        i32 m_counter;
    };
    CTimer m_clock;
};

// @identity-TODO: original record spelling is unavailable.
struct ResourceMachineAnimation {
    i32 m_state;

    union {
        i32 m_value;
        i32 m_counter;
    };
    CTimer m_clock;
};

class CSBI_SideTab;
class CSBI_StatzTabArrow;
class CSBI_WarlordHead;
class CFlyingWarpStone;

const i32 s_gruntOvenReadyFrame = 0x1a;

const i32 s_activateErrId = 0x80e4;
const i32 s_activateErrTag = 0x44b;

const i32 s_setTabErrTag = 0x44a;

GZ_ENUM_CONST_BEGIN(GruntWellPct)
    GRUNT_WELL_EMPTY = 0,
    GRUNT_WELL_FULL = 100
GZ_ENUM_CONST_END(GruntWellPct)

#define DELETE_STATUS_ITEMS(list)                                                                  \
    {                                                                                              \
        POSITION pos = (list).GetHeadPosition();                                                   \
        while (pos) {                                                                              \
            delete static_cast<CStatusBarItem*>((list).GetNext(pos));                              \
        }                                                                                          \
        (list).RemoveAll();                                                                        \
    }

class CGruntzStatusBar {
    inline b32 BeginGruntPlacement(i32 slot);

public:
    CGruntzStatusBar();
    i32 BuildSideTabs();

    RVA(0x000c8980, 0x64)
    ~CGruntzStatusBar() {
        Term();
    }

    i32 BuildActiveTabContent();
    i32 BuildGameTabContent();

    void StartDestructWarning(i32 countdownMs);
    i32 AddFlyingWarpStone(i32 srcX, i32 srcY, i32 fragment);
    void ResetOvens();
    void ResetOven(i32 idx);
    i32 StartNextOven();
    void AddWellGoo(i32 delta);
    void SubtractWellGoo(i32 delta);
    void SetWellGooLevel(i32 value);
    void SetGruntWell(i32 value);
    void UpdateStatusSystems();
    void Reset();
    void ToggleSideTab(i32 unitIndex);
    void SetLeftMachine(i32 initialFrame, i32 state, unsigned long frameDelayMs);
    void SetRightMachine(i32 initialFrame, i32 state, unsigned long frameDelayMs);
    void FinishGruntPlacement(b32 placed);
    void ClearResourceSlot(i32 category, ResourceSlotRow row);
    i32 AddResourceToSlot(i32 category, i32 pickupValue, i32 row);
    i32 AddResourceToRow(i32 pickupValue, i32 row);
    i32 ConsumeReadyGrunt();
    void LockDestructButton(i32 resetWarningAnimation);

    i32 BuildStatusBarTabs();

    i32 BuildLevelOverlay();
    i32 SetNextItem();
    i32 Init(CWap* world);
    i32 Draw();
    i32 OnLButtonDown(u16 mouseFlags, i32 screenX, i32 screenY);
    i32 Update(unsigned long deltaMs);
    void BuildGameTabResumeButton(b32 show);
    void BuildGameTabPauseButton();

    i32 StartOven(i32);
    void UpdateConveyorBelts();
    void UpdateGruntMachine();
    void ResetGruntMachine();
    void UpdateNextItem();
    i32 StartResourceGrinderDrop(i32 pickupValue, i32 barX, i32 barY);
    i32 StartGruntMachine();
    void ResetForLevel(i32);

    void ResetConveyorBelts();

    i32 SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, i32 payload);

    i32 GetNextItem();
    i32 AddSideTab(i32 unitIndex, i32 sampleMode);
    void UpdateOvens();
    void UpdateWell();
    void UpdateResourceGrinderAnimation();
    void RefreshResourceImages();
    void UpdateDestructButton();
    i32 AddStatusBarSprite();
    i32 SetMenuItemState(i32 cmd, i32 state);

    void Term();
    i32 TryActivate();
    i32 Redraw();
    i32 SelectToolResource(ResourceSlotRow row);
    i32 SelectToyResource(ResourceSlotRow row);
    i32 SelectBrickResource(ResourceSlotRow row);
    i32 SetGameTabContent(GameTabContent content, b32 forceReload);
    i32 ClearButtonHighlights(StatusBarTab idx);
    i32 HitTestSideTabs(i32 screenX, i32 screenY);
    i32 Serialize(CArchiver* s);
    i32 Deserialize(CArchiver* s);

    i32 OnLButtonDblClick(u16 keyFlags, i32 screenX, i32 screenY);

    i32 OnLButtonUp(u16 keyFlags, i32 x, i32 y);
    i32 OnMouseMove(u16 keyFlags, i32 screenX, i32 screenY);
    CStatusBarItem* HitTestItems(i32 screenX, i32 screenY);
    void ResetWidgets(b32 deleteCollapsedSprite);
    void ClearActiveTabContent();
    void AddTabItem(i32 tab, CStatusBarItem* item) {
        m_tabLists[tab].AddTail(item);
    }
    i32 ClearUnitSample(i32 unitIndex);
    void FinishResourcePlacement(i32 consumed, i32 pickupValue);
    void ResetResourceSlots();
    i32 TryDiscardSelectedResourceAt(i32 screenX, i32 screenY, i32 pickupValue);
    void CloseLevelOverlay();
    i32 SelectGruntOvenForPlacement(i32 idx);
    i32 SelectUnitAndCenterCamera(i32 unitIndex, i32 trackUnit);

    const RECT* GetBarRect() const {
        return &m_barRect;
    }
    StatusBarDock GetDockState() const {
        return m_position;
    }
    StatusBarTab GetActiveTab() const {
        return m_activeTab;
    }
    void SetActiveTab(StatusBarTab tab) {
        m_activeTab = tab;
    }

private:
    i32 SetPos(i32 state);

public:
    i32 Restore();
    i32 SetSpritePos(i32 x, i32 y);
    i32 HitTestCollapsedSprite(i32 screenX, i32 screenY);
    i32 QueuePickupReward(i32 pickupValue, i32 score);
    void DiscardSelectedResource(i32 pickupValue);

    i32 GoLeft();
    i32 Minimize();

    void CycleMultiplayerPlayer(i32 reverse);

    i32 GoRight();

    StatusBarDock m_position;
    StatusBarDock m_restorePosition;

    class CSprite* m_collapsedSprite;

    CWap* m_world;

    RECT m_barRect;
    i32 m_redrawFrames;
    i32 m_collapsedSpriteX;
    i32 m_collapsedSpriteY;

    CPtrList m_tabLists[8];
    StatusBarTab m_activeTab;
    GameTabContent m_gameTabContent;
    StatusSampleMode m_unitSampleModes[TM_UNITS_PER_PLAYER];
    CSBI_SideTab* m_unitSideTabs[TM_UNITS_PER_PLAYER];

    CSBI_StatzTabArrow* m_unitSampleArrows[TM_UNITS_PER_PLAYER];
    CSBI_MenuItem* m_statzTabButton;
    CSBI_MenuItem* m_resourceTabButton;
    CSBI_MenuItem* m_gruntzTabButton;
    CSBI_MenuItem* m_multiTabButton;
    CSBI_MenuItem* m_gameTabButton;
    CSBI_MenuItem* m_gameResumePauseButton;
    CSBI_MenuItem* m_gameLoadButton;
    CSBI_MenuItem* m_gameSaveButton;
    CSBI_MenuItem* m_gameSettingsButton;
    CSBI_MenuItem* m_gameHelpButton;
    CSBI_MenuItem* m_gameQuitButton;
    CSBI_MenuItem* m_endPrimaryButton;
    CSBI_MenuItem* m_endSecondaryButton;
    CSBI_MenuItem* m_confirmYesButton;
    CSBI_MenuItem* m_confirmNoButton;

    CSBI_ImageSet* m_gruntOvenImages[5];
    CStatusBarItem* m_gruntWellBackground;
    CSBI_WellGoo* m_gruntWellGoo;

    GruntOvenSlot m_gruntOvenSlots[5];

    i32 m_gruntWellLevel;
    i32 m_gruntWellTargetLevel;

    // @identity-TODO: constructor and SerializeClockPair prove both clock objects;
    // only m_reserved2b0 is additionally reset, and neither drives a status-bar action.
    CTimer m_reserved2a0;
    CTimer m_reserved2b0;

    StatusBarResourceSlot m_conveyorSlots[3];
    CSBI_ImageSet* m_conveyorSprites[3];

    ResourceMachineAnimation m_rightMachine;
    ResourceMachineAnimation m_leftMachine;
    CSBI_GruntMachine* m_machineDisplay;
    // @identity-TODO: both words are save-streamed without a status-bar consumer.
    i32 m_reserved34c;
    i32 m_reserved350;
    b32 m_gameplayControlsDisabled;
    b32 m_tabsBuilt;
    i32 m_selectedGruntOvenSlot;
    ResourceSlotRow m_selectedResourceRow;
    CStatusBarItem* m_resourceMainBackground;
    CStatusBarItem* m_resourceMachineFramework;
    CStatusBarItem* m_resourceUpperBackground;
    CStatusBarItem* m_resourceWindowBackground;
    StatusBarResourceSlot m_resourceSlots[12];
    CSBI_ImageSet* m_resourceSlotSprites[12];
    SbiBeltPhase m_resourceDeliveryPhase;
    i32 m_deliveryPickupType;
    CTimer m_resourceDeliveryClock;
    CSBI_ImageSet* m_deliveryItemDisplay;
    // @identity-TODO: unaccessed word required by m_grinderState's retail offset.
    char m_pad4e4[0x4e8 - 0x4e4];
    SbiFallingItemState m_grinderState;
    i32 m_grinderPickupType;
    CTimer m_grinderClock;
    CSBI_ImageSet* m_grinderItemDisplay;
    RECT m_grinderItemRect;
    RECT m_deliveryItemRect;
    i32 m_deliveryTargetX;
    b32 m_resourceDeliveryActive;
    i32 m_pendingResourceDeliveries;

    CPtrArray m_rewardQueue;
    // @identity-TODO: initialized to 1 and save-streamed; reward processing never reads it.
    i32 m_reserved544;

    Coord* GetReward(i32 index) const {
        return static_cast<Coord*>(m_rewardQueue.GetAt(index));
    }
    void ClearRewardQueue() {
        for (i32 i = 0; i < m_rewardQueue.GetSize(); i++) {
            Coord* reward = GetReward(i);
            if (reward) {
                g_coordPool.Push(reward);
            }
        }
        m_rewardQueue.RemoveAll();
    }

    b32 m_layoutLocked;
    CFlyingWarpStone* m_warpStoneFly;
    b32 m_levelOverlayActive;
    b32 m_quitConfirmationActive;
    DestructWarningState m_destructWarningState;
    DestructButtonFrame m_destructButtonFrame;
    CTimer m_destructWarningClock;
    CSBI_ImageSet* m_destructButtonImage;
    b32 m_destructButtonLocked;
    b32 m_observerTabAvailable;
    i32 m_randomRewardThresholds[38];
    i32 m_displayHeight;
    CDirectSoundBuffer* m_destructWarningSound;

    CSBI_WarlordHead* m_multiplayerHeadButtons[4];
    i32 m_multiplayerPlayerIndex;
};

inline CGruntzStatusBar::CGruntzStatusBar() {
    m_statzTabButton = NULL;
    m_resourceTabButton = NULL;
    m_gruntzTabButton = NULL;
    m_multiTabButton = NULL;
    m_gameTabButton = NULL;
    m_gameResumePauseButton = NULL;
    m_gameLoadButton = NULL;
    m_gameSaveButton = NULL;
    m_gameSettingsButton = NULL;
    m_gameHelpButton = NULL;
    m_gameQuitButton = NULL;
    m_destructWarningSound = NULL;
    m_endPrimaryButton = NULL;
    m_endSecondaryButton = NULL;
    m_confirmYesButton = NULL;
    m_confirmNoButton = NULL;
    m_collapsedSprite = NULL;
    m_world = NULL;
    m_redrawFrames = 0;
    m_activeTab = TAB_NONE;
    m_gameplayControlsDisabled = false;
    m_tabsBuilt = false;
    m_levelOverlayActive = false;
    m_quitConfirmationActive = false;
    m_displayHeight = 0x1e0;
    m_multiplayerPlayerIndex = 0;
    memset(m_unitSampleModes, 0, sizeof(m_unitSampleModes));
    memset(m_unitSideTabs, 0, sizeof(m_unitSideTabs));
    memset(m_unitSampleArrows, 0, sizeof(m_unitSampleArrows));
    memset(m_gruntOvenImages, 0, sizeof(m_gruntOvenImages));
    memset(m_conveyorSprites, 0, sizeof(m_conveyorSprites));
    memset(m_resourceSlotSprites, 0, sizeof(m_resourceSlotSprites));
    memset(m_multiplayerHeadButtons, 0, sizeof(m_multiplayerHeadButtons));
    m_resourceMainBackground = NULL;
    m_resourceUpperBackground = NULL;
    m_resourceWindowBackground = NULL;
    m_resourceMachineFramework = NULL;
    m_deliveryItemDisplay = NULL;
    m_grinderItemDisplay = NULL;
    m_machineDisplay = NULL;
    m_destructButtonImage = NULL;
    m_gruntWellBackground = NULL;
    m_gruntWellGoo = NULL;
    m_gruntWellTargetLevel = GRUNT_WELL_EMPTY;
    m_gruntWellLevel = GRUNT_WELL_EMPTY;
    m_reserved544 = 1;
    m_layoutLocked = false;
    m_warpStoneFly = NULL;
    m_destructButtonLocked = false;
}

#endif // GRUNTZ_SBI_RECTONLY_H
