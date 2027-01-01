#ifndef SRC_GRUNTZ_CPLAY_H
#define SRC_GRUNTZ_CPLAY_H

#include <rva.h>

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <Gruntz/ClockInterval.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GlyphStringDraw.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/PlayerCommandKind.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/SaveMgr.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/State.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/Timer.h>
#include <Gruntz/View.h>
#include <Gruntz/ViewportResizeMode.h>
#include <Wwd/WwdObjectType.h>

class CMidiMgr;
class MidiSequence;
class CStatsMgr;
class CGruntzChatBox;
class CChatMgr;
class CAmbientSoundMgr;
class CVoiceMgr;
class CCommandMgr;
class CGruntMgr;
class CGruntzStatusBar;
class CMiniMap;
class CTriggerMgr;
class CDynamic;
class CSprite;

class CMulti;

class CArchiver;

class CImage;

class CImageSet;

class CPlayerSlot;

GZ_ENUM_CONST_BEGIN(ScrollEdge)
    SCROLL_EDGE_LEFT = 1,
    SCROLL_EDGE_TOP = 2,
    SCROLL_EDGE_RIGHT = 4,
    SCROLL_EDGE_BOTTOM = 8
GZ_ENUM_CONST_END(ScrollEdge)

// Indices of the asset groups that are not the grunt of a tool or toy; those use the pickup's id.
GZ_ENUM_CONST_BEGIN(AssetGroupIndex)
    ASSETGROUP_HAREKRISHNA = 33,
    ASSETGROUP_REAPER = 34,
    ASSETGROUP_NAPOLEAN = 35,
    ASSETGROUP_VIKING = 36,
    ASSETGROUP_PATTON = 37
GZ_ENUM_CONST_END(AssetGroupIndex)

GZ_ENUM_CONST_BEGIN(CameraBookmarkLimit)
    MAX_CAMERA_BOOKMARKS = 4
GZ_ENUM_CONST_END(CameraBookmarkLimit)

class CPlay : public CState {
public:
    inline void SetSavedGameTimeMs(u32 timeMs);
    inline void ClearSaveSlot();
    inline void SetCompletedFinalLevel(b32 completed);
    inline void SetReturningToMenu(b32 returning);
    inline void SetInitialFramePending(b32 pending);

    CTriggerMgr* GetTileTriggers() const {
        return m_tileTriggers;
    }

    QuestLevel CurrentQuestLevel() const {
        return static_cast<QuestLevel>(m_levelIndex);
    }

protected:
    void DrawCustomLevelBanner();

public:
    void DrawDebugStatsFull();

    CPlay();
    virtual ~CPlay() OVERRIDE;

    RVA(0x0008c910, 0x6)
    virtual i32 GetType() OVERRIDE {
        return GAMESTATE_PLAY;
    }
    virtual i32 OnUpdate() OVERRIDE;

    virtual i32 Init(CGruntzMgr*, i32, i32) OVERRIDE;

    virtual void Term() OVERRIDE;

    virtual i32 OnRebuild() OVERRIDE;

    virtual i32 OnRestore() OVERRIDE;
    virtual i32 OnEnter(i32 previousState) OVERRIDE;
    virtual i32 OnExit(i32 nextState) OVERRIDE;
    virtual i32 OnChar(i32 charCode, long keyData) OVERRIDE;
    virtual i32 OnKeyDown(i32 virtualKey, long keyData) OVERRIDE;
    virtual i32 OnKeyUp(i32 virtualKey, long keyData) OVERRIDE;
    virtual i32 OnLButtonDown(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual i32 OnLButtonUp(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual i32 OnLButtonDblClick(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual i32 OnRButtonDown(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual i32 OnRButtonUp(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual i32 OnRButtonDblClick(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    RVA(0x0008c970, 0x1c)
    virtual i32 OnMouseMove(u16 keyFlags, i32 cursorX, i32 cursorY) OVERRIDE {
        m_cursorX = cursorX;
        m_cursorY = cursorY;
        return 1;
    }
    virtual i32 OnNextLevel() OVERRIDE;
    virtual i32 Pause() OVERRIDE;
    virtual i32 UnPause() OVERRIDE;

    RVA(0x0008c930, 0x3)
    virtual i32 UnusedPlayQuery() {
        return 0;
    }
    RVA(0x0008c950, 0x3)
    virtual i32 GetGameFrameNumber() {
        return 0;
    }

    virtual i32 CountObjectsByCategory(WwdObjectType category);

    virtual i32 SetRezDirs();

    virtual i32 SetLevel(i32 level, i32 unused);

    virtual i32 HandleDragMove(i32 keyFlags, i32 x, i32 y);
    virtual void UnloadLevel();
    virtual void ClearLevelState();
    virtual void ModeCleanup();

    virtual i32 DrawStateMessage();

    virtual void OnSharedAssetDirectoriesResolved();

    virtual void DrawChatMessages(HDC dc);

    virtual void UpdateGameplayInput();

    virtual void UpdateWorldFrame();
    virtual i32 UpdateWorldFixedSteps();

protected:
    virtual i32 LoadMusic(i32);

    virtual i32 LoadWorld(i32);

public:
    Coord* StartMarkerAt(i32 index) {
        return static_cast<Coord*>(m_startMarkers.GetAt(index));
    }
    i32 StartMarkerCount() {
        return m_startMarkers.GetSize();
    }
    Coord* PlacedObjectCellAt(i32 group, i32 index) {
        return static_cast<Coord*>(m_placedObjectCells[group].GetAt(index));
    }
    i32 PlacedObjectCellCount(i32 group) {
        return m_placedObjectCells[group].GetSize();
    }
    Coord* CameraBookmarkAt(i32 index) {
        return static_cast<Coord*>(m_cameraBookmarks.GetAt(index));
    }
    void SetCameraBookmarkAt(i32 index, Coord* bookmark) {
        m_cameraBookmarks.SetAt(index, bookmark);
    }
    i32 CameraBookmarkCount() {
        return m_cameraBookmarks.GetSize();
    }
    inline void FreeLevelTimer();
    inline void HandleSelectionGroupKey(i32 slot);
    inline void FreeStartMarkers();
    inline void FreePlacedObjectCells(i32 group);

    i32 RestoreCursorSaveUnder();

    void DrawMessageText(
        i32 messageId,
        i32 fontSelection,
        b32 toFrontPage,
        i32 red,
        i32 green,
        i32 blue,
        b32 centerText,
        RECT* bounds
    );

    i32 ShowHelpMessage(i32 messageId);

    void DrawMessageFrame(i32 index, b32 useFront);

    void DrawSaveMessage(i32 messageId);
    i32 LoadGruntz(CMulti* multiplayerSession);

    i32 StepViewportResize();
    i32 GetMidi();
    inline void UpdateAmbientMusic();
    inline void DrawVisibleWorld();
    inline void DrawWorldView();
    void StepScroll();
    i32 DoBlackScreen(b32 active);
    i32 SetTinyViewportCurse(b32 active);
    i32 DoScreenShake(b32 active);
    i32 DoRandomColors(b32 active);

    i32 ShrinkView(i32 step);
    i32 EnlargeView(i32 step);
    i32 DrawDarknessView();

    i32 ResetViewport();

    void StartCurseMidi();
    void StopCurseMidi();

    i32 ProfileDeltaFrame();
    i32 ProfileInputFrame();

    void DrawDebugStats();

    i32 LoadCursorAnimation(
        const char* spriteKey,
        i32 initialFrame,
        b32 animate,
        i32 frameDelayMs,
        b32 tintForPlayer
    );
    i32 AdvanceCursorAnimation(i32 elapsedMs);
    i32 SetCameraPosition(i32 worldX, i32 worldY);

    i32 OnStatusBarDockChanged(StatusBarDock dock, StatusBarDock unused);

    b32 AddGruntz();
    i32 ValidateLevelTiles();

    i32 UpdateProgressBar(b32 final);
    i32 DiscardQueuedInput();

protected:
    i32 LoadLevelAnis(i32 force);

public:
    i32 DrawLevelInfoText();

    i32 InitProgressBar();

    i32 ForwardReady();
    void ResetRightClickState();

    i32 PrepareReturnToMenu();

    i32 SelectCursor(i32 cursorId);

    i32 ExecuteCommand(
        u8 playerIndex,
        u8 unitIndex,
        u8 commandKind,
        u16 targetXOrPlayerIndex,
        u16 targetYOrUnitIndex,
        u8 pickupType,
        u8 unusedScheduleSlot
    );
    i32 Flip();

    i32 CloseLevelOverlay(i32 unused);
    i32 ClearPlacedObjects();
    i32 ResetCursor();

    i32 SetDefeatCountdown(b32 active, i32 durationMs);
    inline void CancelDefeatCountdown();
    i32 CanQuickSave();
    i32 FinishSelectionDrag();

    i32 DrawWorldPresent();

    i32 OpenLevelOverlay(b32 showQuitConfirmation);

protected:
    i32 LoadLevelTiles(i32 force);

    i32 LoadLevelSounds(i32 force);
    i32 LoadLevelImages(i32 force);
    i32 LoadGameImages(i32 force);
    i32 LoadGameSounds(i32 force);
    i32 LoadGameAnis(i32 force);

    i32 LoadGruntzSounds(CMulti* multiplayerSession);

    i32 LoadGruntzImages(CMulti* multiplayerSession);

    i32 LoadGruntzAnis(CMulti* multiplayerSession);

public:
    i32 EnterMode(GameStateId mode);
    i32 StartLevelPlay();

    i32 FindStartPointAt(i32 x, i32 y, i32* outX, i32* outY);

    i32 AddLevelGruntz();

protected:
    i32 SetSoundDelays();

public:
    i32 UnloadGruntz(CMulti* multiplayerSession);

    i32 LoadRequiredCharacterAssets(CMulti* multiplayerSession, b32* loadedAssetGroups);

    i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);

    i32 SerializeHeader(CArchiver* ar, SerialMode mode, LogicTypeId typeId, i32 payload);
    i32 Save(CArchiver* ar);
    i32 Load(CArchiver* ar);

    // @identity-TODO: only CString construction/destruction identifies this member;
    // the following unaccessed word preserves m_returnToMenuOnComplete's retail offset.
    CString m_reserved1b4;
    char m_pad1b8[0x1bc - 0x1b8];
    b32 m_returnToMenuOnComplete;
    b32 m_completedFinalLevel;
    b32 m_initialFramePending;
    // @identity-TODO: initialized to zero with the play state; no semantic read.
    i32 m_reserved1c8;
    i32 m_savedGameTimeMs;

    SaveSlot m_saveSlot;
    i32 m_packetsRcvd;
    i32 m_packetsSent;
    i32 m_rngSeed;

    CGruntzStatusBar* m_statusBar;

    CGruntzChatBox* m_chatBox;

    CTriggerMgr* m_tileTriggers;
    b32 m_statusBarDragActive;
    b32 m_dragInProgress;
    // @identity-TODO: initialized and save-streamed, but never used by play logic.
    i32 m_reserved2f0;
    i32 m_selectedCursorId;
    i32 m_cursorId;
    Coord m_cursorOffset;
    i32 m_selectionAnchorX;
    i32 m_selectionAnchorY;
    b32 m_selectionDragActive;
    CRect m_selectionRect;

    CMiniMap* m_minimap;
    CTimer m_carriedGruntVoiceTimer;

    CTimer m_introMusicTimer;
    b32 m_introMusicComplete;
    CTimer m_syncTiming;
    Coord m_tileClick;
    b32 m_gruntPlacementActive;
    b32 m_pickupPlacementActive;

    CPtrArray m_startMarkers;

    struct Anchor {
        i32 m_x;
        i32 m_y;
    };
    Anchor m_anchors[4];

    CPtrArray m_placedObjectCells[4];
    CLevelTimer* m_levelTimer;
    CTimer m_messageBlinkTimer;
    b32 m_messageBlinkVisible;
    i32 m_lastMessageId;
    CString m_messageText;
    b32 m_drewThisFrame;

    POINT m_pathPreviewSource;
    POINT m_pathPreviewDestination;
    i16 m_pathPreviewColor;

    CTimer m_tinyViewportCurseTimer;
    CTimer m_darknessCurseTimer;
    CTimer m_monitorCurseTimer;
    CTimer m_randomColorsCurseTimer;
    b32 m_tinyViewportCurseActive;
    b32 m_darknessCurseActive;
    b32 m_monitorCurseActive;
    b32 m_randomColorsCurseActive;
    ViewportResizeMode m_viewportResizeMode;
    b32 m_inputBlocked;

    CPtrArray m_cameraBookmarks;
    i32 m_cameraBookmarkIndex;
    CTimer m_defeatCountdownTiming;
    b32 m_defeatCountdownActive;
    i32 m_scrollEdgeActive;
    i32 m_scrollEdgeLock;
    i32 m_loadingBarStep;

    CImage *m_loadingBarFill, *m_loadingBarEnd, *m_loadingBarStart;

    CImageSet* m_cursorSprite;
    CImage* m_cursorImage;
    b32 m_cursorUsesPlayerTint;
    i32 m_cursorFrameDelayMs;
    i32 m_cursorFrameCountdownMs;
    i32 m_cursorFrameIndex;

    CSprite* m_cursorSnapSprite;
    b32 m_cursorAnimationActive;
    b32 m_loadingScreenVisible;
    b32 m_playerCommandPending;
    b32 m_levelTimeExpired;
    b32 m_waitingForStart;
    b32 m_levelOverlayOpen;
    b32 m_helpMessageActive;
    b32 m_cursorTargetValid;
    i32 m_lastScrollTimeX;
    i32 m_lastScrollTimeY;
    i32 m_stepCountdown;
    i32 m_focusPlayerIndex;
    MidiSequence* m_savedMusicSequence;

    i32 SaveUnderAndDrawCursor(CVirtPage* page);
    i32 SetCursor(i32 cursorId, b32 targetValid);
    i32 LoadScrollSpeedOptions();
    i32 LoadGrunt(i32 gruntType, i32 loadAssets, i32 showLoadingText, CMulti* multiplayerSession);

    i32 BuildRockAndCoveredPowerupLogics();
    i32 RandomizePlayerAssignments();
};

ColorTint FindAvailablePlayerColor();
void SetPlayerColorAvailable(ColorTint color, b32 available);
i32 IsPlayerColorAvailable(ColorTint color);
void ResetPlayerColorAvailability();

extern GruntDeathType g_areaPitDeath;

extern b32 g_skipNextRestoreMessage;
extern i32 g_deactivateProfileMs;
extern i32 g_flipProfileMs;
extern b32 g_playerColorAvailable[TINT_COUNT];

extern i32 g_lastLevelNum;
extern GruntDeathType g_nHazardDeath;
GZ_ENUM_CONST_BEGIN(SecretLevel)
    SECRET_LEVEL_OFFSET = 100
GZ_ENUM_CONST_END(SecretLevel)

extern b32 g_levelBias100;
extern char* g_colorNames[];
extern char* g_difficultyNames[];

void StartScreenShake(
    i32 durationMs,
    i32 amplitudeX,
    i32 amplitudeY,
    i32 minDelayMs,
    i32 maxDelayMs
);
CString GetColorName(i32 colorIdx, b32 upper);
CString GetDifficultyName(i32 diffIdx, b32 upper);

i32 LayerBlitFrame(CWap* surfaceMgr, CImage* src, i32 x, i32 y, b32 useFront, b32 useColorKey);
void UpdateMgrScroll(CGruntzMgr* pm, CGruntzStatusBar* bar, b32 snapFlag);
void Cmd_ResetScroll();
i32 InitLevel(i32 levelIndex);
void ActiveWait(u32 ms);

inline CPlay::~CPlay() {
    CPlay::Term();
}

inline CPlay::CPlay() {
    m_returnToMenuOnComplete = false;
    m_completedFinalLevel = false;
    m_reserved1c8 = 0;
    m_chatBox = NULL;
    m_levelTimer = NULL;
    m_statusBar = NULL;
    m_tileTriggers = NULL;
    m_cursorSprite = NULL;
    m_cursorSnapSprite = NULL;
    m_reserved2f0 = 0;
    m_packetsRcvd = 0;
    m_packetsSent = 0;
    m_selectedCursorId = 0;
    m_cursorId = -1;
    m_minimap = NULL;
    m_cursorUsesPlayerTint = false;
    m_defeatCountdownActive = false;
    m_introMusicComplete = true;
    m_stepCountdown = 0;
    m_savedMusicSequence = NULL;
    m_selectionDragActive = false;
    m_statusBarDragActive = false;
    m_playerCommandPending = false;
    m_gruntPlacementActive = false;
    m_pickupPlacementActive = false;
    m_dragInProgress = false;
    m_cursorTargetValid = false;
}

#endif // SRC_GRUNTZ_CPLAY_H
