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

    i32 m_frameIndex;
    CTimer m_clock;
};

// @identity-TODO: original record spelling is unavailable.
struct ResourceMachineAnimation {
    i32 m_state;

    i32 m_frameIndex;
    CTimer m_clock;
};

class CSBI_SideTab;
class CSBI_StatzTabArrow;
class CSBI_WarlordHead;
class CFlyingWarpStone;

GZ_ENUM_CONST_BEGIN(StatusBarErrorString)
    IDS_ADD_STATUS_BAR_ITEMS = 0x80e4
GZ_ENUM_CONST_END(StatusBarErrorString)

GZ_ENUM_CONST_BEGIN(StatusBarExtent)
    GRUNT_OVEN_COUNT = 5,
    RESOURCE_CATEGORY_COUNT = 3,
    RESOURCE_ROW_COUNT = 4,
    STATUSBAR_TAB_LIST_COUNT = 8
GZ_ENUM_CONST_END(StatusBarExtent)

GZ_ENUM_CONST_BEGIN(GruntOvenIndex)
    GRUNT_OVEN_NONE = -1,
    GRUNT_OVEN_ANY_READY = -1
GZ_ENUM_CONST_END(GruntOvenIndex)

GZ_ENUM_CONST_BEGIN(GruntOvenFrame)
    GRUNT_OVEN_FRAME_EMPTY = 1,
    GRUNT_OVEN_FRAME_READY = 26
GZ_ENUM_CONST_END(GruntOvenFrame)

GZ_ENUM_CONST_BEGIN(ResourceCategory)
    RESOURCE_TOOLZ = 0,
    RESOURCE_TOYZ = 1,
    RESOURCE_BRICKZ = 2
GZ_ENUM_CONST_END(ResourceCategory)

GZ_ENUM_CONST_BEGIN(ResourceChipState)
    RESOURCE_CHIP_EMPTY = 0,
    RESOURCE_CHIP_STORED = 1
GZ_ENUM_CONST_END(ResourceChipState)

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
    b32 AddAllSideTabs();

    RVA(0x000c8980, 0x64)
    ~CGruntzStatusBar() {
        Term();
    }

    b32 BuildActiveTabContent();
    b32 AddGameTabItems();

    void StartDestructWarning(i32 countdownMs);
    b32 AddFlyingWarpStone(i32 srcX, i32 srcY, i32 fragment);
    void ResetOvens();
    void ResetOven(i32 idx);
    b32 StartNextOven();
    void AddWellGoo(i32 delta);
    void SubtractWellGoo(i32 delta);
    void SetWellGooLevel(i32 value);
    void SetWellLevel(i32 value);
    void UpdateStatusSystems();
    void Reset();
    void ToggleSideTab(i32 unitIndex);
    void SetLeftMachine(i32 frameIndex, i32 state, unsigned long frameDelayMs);
    void SetRightMachine(i32 frameIndex, i32 state, unsigned long frameDelayMs);
    void FinishGruntPlacement(b32 placed);
    void ResetResourceChip(i32 category, i32 row);
    b32 AddResourceChip(i32 category, i32 pickup, i32 row);
    b32 AddResourceChip(i32 pickup, i32 row);
    b32 ConsumeReadyGrunt();
    void LockDestructButton(b32 stopWarning);

    b32 AddAllItems();

    b32 AddDialogItems();
    b32 SetNextItem();
    b32 Init(CWap* world);
    b32 Draw();
    b32 OnLButtonDown(u16 keyFlags, i32 screenX, i32 screenY);
    b32 Update(unsigned long deltaMs);
    void BuildGameTabResumeButton(b32 show);
    void BuildGameTabPauseButton();

    b32 StartOven(i32 idx);
    void UpdateConveyorBelts();
    void UpdateGruntMachine();
    void ResetGruntMachine();
    void UpdateNextItem();
    b32 SetFallingItem(i32 pickup, i32 barX, i32 barY);
    b32 StartGruntMachine();
    void ResetForLevel(i32 level);

    void ResetConveyorBelts();

    b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);

    i32 GetNextItem();
    b32 AddSideTab(i32 unitIndex, i32 sampleMode);
    void UpdateOvens();
    void UpdateWell();
    void UpdateFallingItem();
    void RefreshResourceImages();
    void UpdateDestructButton();
    b32 AddStatusBarSprite();
    b32 SetMenuItemState(i32 cmd, i32 state);

    void Term();
    b32 TryActivate();
    b32 Redraw();
    b32 SelectToolResource(ResourceSlotRow row);
    b32 SelectToyResource(ResourceSlotRow row);
    b32 SelectBrickResource(ResourceSlotRow row);
    b32 SetGameTabContent(GameTabContent content, b32 forceReload);
    b32 ClearButtonHighlights(StatusBarTab tab);
    i32 HitTestSideTabs(i32 screenX, i32 screenY);
    b32 Save(CArchiver* ar);
    b32 Load(CArchiver* ar);

    b32 OnLButtonDblClick(u16 keyFlags, i32 screenX, i32 screenY);

    b32 OnLButtonUp(u16 keyFlags, i32 screenX, i32 screenY);
    b32 OnMouseMove(u16 keyFlags, i32 screenX, i32 screenY);
    CStatusBarItem* HitTestItems(i32 screenX, i32 screenY);
    void RemoveAllItems(b32 deleteCollapsedSprite);
    void ClearActiveTabContent();
    void AddTabItem(StatusBarTab tab, CStatusBarItem* item) {
        m_tabLists[IDX(tab)].AddTail(item);
    }
    b32 HideSideTab(i32 unitIndex);
    void FinishResourcePlacement(b32 consumed, i32 pickup);
    void ResetResourceChipz();
    b32 TryDiscardSelectedResourceAt(i32 screenX, i32 screenY, i32 pickup);
    void CloseLevelOverlay();
    b32 SelectGruntOvenForPlacement(i32 idx);
    b32 SelectUnitAndCenterCamera(i32 unitIndex, b32 trackUnit);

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
    b32 SetPos(i32 state);

public:
    b32 Restore();
    b32 SetSpritePos(i32 x, i32 y);
    b32 HitTestCollapsedSprite(i32 screenX, i32 screenY);
    b32 QueuePickupReward(i32 pickup, i32 score);
    void ShredItem(i32 pickup);

    b32 GoLeft();
    b32 Minimize();

    void CycleMultiplayerPlayer(b32 reverse);

    b32 GoRight();

    StatusBarDock m_position;
    StatusBarDock m_restorePosition;

    class CSprite* m_collapsedSprite;

    CWap* m_world;

    RECT m_barRect;
    i32 m_redrawFrames;
    i32 m_collapsedSpriteX;
    i32 m_collapsedSpriteY;

    CPtrList m_tabLists[STATUSBAR_TAB_LIST_COUNT];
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

    CSBI_ImageSet* m_gruntOvenImages[GRUNT_OVEN_COUNT];
    CStatusBarItem* m_gruntWellBackground;
    CSBI_WellGoo* m_gruntWellGoo;

    GruntOvenSlot m_gruntOvenSlots[GRUNT_OVEN_COUNT];

    i32 m_gruntWellLevel;
    i32 m_gruntWellTargetLevel;

    // @identity-TODO: constructor and SerializeClockPair prove both clock objects;
    // only m_reserved2b0 is additionally reset, and neither drives a status-bar action.
    CTimer m_reserved2a0;
    CTimer m_reserved2b0;

    StatusBarResourceSlot m_conveyorBelts[RESOURCE_CATEGORY_COUNT];
    CSBI_ImageSet* m_conveyorBeltImages[RESOURCE_CATEGORY_COUNT];

    ResourceMachineAnimation m_rightMachine;
    ResourceMachineAnimation m_leftMachine;
    CSBI_GruntMachine* m_gruntMachineImage;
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
    StatusBarResourceSlot m_resourceChips[RESOURCE_CATEGORY_COUNT][RESOURCE_ROW_COUNT];
    CSBI_ImageSet* m_resourceChipImages[RESOURCE_CATEGORY_COUNT][RESOURCE_ROW_COUNT];
    NextItemState m_nextItemState;
    i32 m_nextItem;
    CTimer m_nextItemClock;
    CSBI_ImageSet* m_nextItemImage;
    // @identity-TODO: unaccessed word required by m_fallingItemState's retail offset.
    char m_pad4e4[0x4e8 - 0x4e4];
    FallingItemState m_fallingItemState;
    i32 m_fallingItem;
    CTimer m_fallingItemClock;
    CSBI_ImageSet* m_fallingItemImage;
    RECT m_fallingItemRect;
    RECT m_nextItemRect;
    i32 m_nextItemTargetX;
    b32 m_gruntMachineRunning;
    i32 m_pendingItemCount;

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
    i32 m_categoryThresholds[RESOURCE_CATEGORY_COUNT];
    i32 m_brickThresholds[4];
    i32 m_toyThresholds[10];
    i32 m_toolThresholds[21];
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
    m_displayHeight = 480;
    m_multiplayerPlayerIndex = 0;
    memset(m_unitSampleModes, 0, sizeof(m_unitSampleModes));
    memset(m_unitSideTabs, 0, sizeof(m_unitSideTabs));
    memset(m_unitSampleArrows, 0, sizeof(m_unitSampleArrows));
    memset(m_gruntOvenImages, 0, sizeof(m_gruntOvenImages));
    memset(m_conveyorBeltImages, 0, sizeof(m_conveyorBeltImages));
    memset(m_resourceChipImages, 0, sizeof(m_resourceChipImages));
    memset(m_multiplayerHeadButtons, 0, sizeof(m_multiplayerHeadButtons));
    m_resourceMainBackground = NULL;
    m_resourceUpperBackground = NULL;
    m_resourceWindowBackground = NULL;
    m_resourceMachineFramework = NULL;
    m_nextItemImage = NULL;
    m_fallingItemImage = NULL;
    m_gruntMachineImage = NULL;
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

#endif // GRUNTZ_CGRUNTZSTATUSBAR_H
