#ifndef SRC_GRUNTZ_CPLAY_H
#define SRC_GRUNTZ_CPLAY_H

#include <rva.h>

#include <Gruntz/ColorTint.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/DrawText.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/LevelTimer.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/PlayerCommandKind.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/SaveMgr.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/State.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/Timer.h>
#include <Gruntz/ToolCursorId.h>
#include <Gruntz/UnsetCoord.h>
#include <Gruntz/View.h>
#include <Gruntz/ViewportResizeMode.h>
#include <Gruntz/WarpStonePiece.h>
#include <Wap/Wap.h>
#include <Wwd/PageMgr.h>
#include <Wwd/TransientDrawList.h>
#include <Wwd/WorldMgr.h>
#include <Wwd/WwdObjectType.h>

#include <string.h>

class CMidiMgr;
class CMidi;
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

// A warp position or level that is not in the settings.
GZ_ENUM_CONST_BEGIN(WarpSetting)
    WARP_UNSET = -1
GZ_ENUM_CONST_END(WarpSetting)

GZ_ENUM_CONST_BEGIN(CameraBookmarkLimit)
    CAMERA_BOOKMARK_NONE = -1,
    MAX_CAMERA_BOOKMARKS = 4
GZ_ENUM_CONST_END(CameraBookmarkLimit)

class CPlay : public CState {
public:
    void SetSavedGameTimeMs(u32 timeMs) {
        m_savedGameTimeMs = timeMs;
    }
    void ClearSaveSlot() {
        memset(&m_saveSlot, 0, sizeof(m_saveSlot));
    }
    void SetCompletedFinalLevel(b32 completed) {
        m_completedFinalLevel = completed;
    }
    void SetInitialFramePending(b32 pending) {
        m_initialFramePending = pending;
    }

    CGruntzStatusBar* GetStatusBar() const {
        return m_statusBar;
    }
    CTriggerMgr* GetTileTriggers() const {
        return m_tileTriggers;
    }

    CLevelTimer* GetLevelTimer() const {
        return m_levelTimer;
    }
    b32 IsLevelTimeExpired() const {
        return m_levelTimeExpired;
    }
    void SetLevelTimeExpired(b32 levelTimeExpired) {
        m_levelTimeExpired = levelTimeExpired;
    }
    b32 IsCursorTargetValid() const {
        return m_cursorTargetValid;
    }
    b32 IsPlayerCommandPending() const {
        return m_playerCommandPending;
    }
    void SetRedrawFrames(i32 redrawFrames) {
        m_redrawFrames = redrawFrames;
    }

    QuestLevel CurrentQuestLevel() const {
        return static_cast<QuestLevel>(m_levelIndex);
    }

protected:
    void DrawCustomLevelBanner();

public:
    void DisplayDebugInfo();

    CPlay();
    virtual ~CPlay() OVERRIDE {
        CPlay::Term();
    }

    RVA(0x0008c910, 0x6)
    virtual i32 GetType() OVERRIDE {
        return GAMESTATE_PLAY;
    }
    virtual b32 OnUpdate() OVERRIDE;

    virtual b32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;

    virtual void Term() OVERRIDE;

    virtual b32 OnRebuild() OVERRIDE;

    virtual b32 OnRestore() OVERRIDE;
    virtual b32 OnEnter(i32 previousState) OVERRIDE;
    virtual b32 OnExit(i32 nextState) OVERRIDE;
    virtual b32 OnChar(i32 charCode, long keyData) OVERRIDE;
    virtual b32 OnKeyDown(i32 virtualKey, long keyData) OVERRIDE;
    virtual b32 OnKeyUp(i32 virtualKey, long keyData) OVERRIDE;
    virtual b32 OnLButtonDown(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnLButtonUp(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnLButtonDblClick(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnRButtonDown(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnRButtonUp(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnRButtonDblClick(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnNextLevel() OVERRIDE;
    virtual b32 Pause() OVERRIDE;
    virtual b32 UnPause() OVERRIDE;

    RVA(0x0008c930, 0x3)
    virtual i32 UnusedPlayQuery() {
        return 0;
    }
    RVA(0x0008c950, 0x3)
    virtual i32 GetGameFrameNumber() {
        return 0;
    }
    RVA(0x0008c970, 0x1c)
    virtual b32 OnMouseMove(u16 keyFlags, i32 cursorX, i32 cursorY) OVERRIDE {
        m_cursorX = cursorX;
        m_cursorY = cursorY;
        return true;
    }

    virtual i32 CountObjectsByCategory(WwdObjectType category);

    virtual b32 SetRezDirs();

    virtual b32 SetLevel(i32 level, i32 unused);

    virtual b32 UpdateDrag(i32 keyFlags, i32 x, i32 y);
    virtual void TermLevel();
    virtual void ClearLevelState();
    virtual void TermLevelResources();

    virtual b32 ShowPauseScreen();

    virtual void OnSharedAssetDirectoriesResolved();

    virtual void DisplayChatMessages(HDC dc);

protected:
    virtual void UpdateUserInput();

public:
    virtual void UpdateWorldFrame();
    virtual i32 UpdateLogic();

protected:
    virtual b32 LoadMusic(i32);

    virtual b32 LoadWorld(i32);

public:
    CPoint* StartMarkerAt(i32 index) {
        return static_cast<CPoint*>(m_startMarkers.GetAt(index));
    }
    i32 StartMarkerCount() {
        return m_startMarkers.GetSize();
    }
    CPoint* PlacedObjectCellAt(i32 group, i32 index) {
        return static_cast<CPoint*>(m_placedObjectCells[group].GetAt(index));
    }
    i32 PlacedObjectCellCount(i32 group) {
        return m_placedObjectCells[group].GetSize();
    }
    CPoint* CameraBookmarkAt(i32 index) {
        return static_cast<CPoint*>(m_cameraBookmarks.GetAt(index));
    }
    void SetWarpStonePosition(i32 index, i32 x, i32 y) {
        m_warpStonePositions[index].x = x;
        m_warpStonePositions[index].y = y;
    }

    void SetCameraBookmarkAt(i32 index, CPoint* bookmark) {
        m_cameraBookmarks.SetAt(index, bookmark);
    }
    i32 CameraBookmarkCount() {
        return m_cameraBookmarks.GetSize();
    }
    void FreeLevelTimer() {
        CLevelTimer* timer = m_levelTimer;
        if (timer != NULL) {
            timer->Term();
            delete timer;
            m_levelTimer = NULL;
        }
    }
    void FreeStartMarkers() {
        for (i32 i = 0; i < StartMarkerCount(); i++) {
            CPoint* node = StartMarkerAt(i);
            if (node != NULL) {
                g_coordPool.Push(node);
            }
        }
        m_startMarkers.RemoveAll();
    }
    void FreePlacedObjectCells(i32 group) {
        for (i32 i = 0; i < PlacedObjectCellCount(group); i++) {
            CPoint* node = PlacedObjectCellAt(group, i);
            if (node != NULL) {
                g_coordPool.Push(node);
            }
        }
        m_placedObjectCells[group].RemoveAll();
    }

protected:
    b32 RestoreCursorBackground();

public:
    void DisplayTextMessage(
        i32 messageId,
        i32 fontSelection,
        b32 toFrontPage,
        i32 red,
        i32 green,
        i32 blue,
        b32 centerText,
        RECT* bounds
    );

    b32 ShowHelpMessage(i32 messageId);

    void DisplayImageMessage(i32 index, b32 useFront);

    void DrawSaveMessage(i32 messageId);
    b32 LoadGruntz(CMulti* multiplayerSession);

    b32 ChangeView();
    i32 GetMidi();
    inline void UpdateAmbientMusic();
    inline void DrawMiniMap();
    void DrawVisibleWorld() {
        m_world->m_level->Draw(m_world->GetPageMgr()->GetBackPage(), m_world->GetDynamicMgr());
        m_world->GetTransientDrawList()->RenderAndPrune(
            m_world->GetPageMgr()->GetBackPage(),
            m_world->GetPageMgr()->GetOverlayPage()
        );
    }
    void DrawWorldView() {
        if (m_darknessCurseActive != false) {
            DrawDarknessView();
        } else {
            DrawVisibleWorld();
        }
    }
    void ShowCursorSnapSprite();
    b32 DoBlackScreen(b32 active);
    b32 SetTinyViewportCurse(b32 active);
    b32 DoScreenShake(b32 active);
    b32 DoRandomColors(b32 active);

    b32 ShrinkView(i32 step);
    b32 EnlargeView(i32 step);
    b32 DrawDarknessView();

    b32 RestoreViewport();

    void StartCurseMidi();
    void StopCurseMidi();

    b32 ProfileDeltaFrame();
    b32 ProfileInputFrame();

    void DrawDebugStats();

protected:
    b32 SetCursorImages(
        const char* spriteKey,
        i32 initialFrame,
        b32 animate,
        unsigned long frameDelayMs,
        b32 tintForPlayer
    );

    b32 UpdateCursor(unsigned long elapsedMs);

public:
    b32 SetViewCenter(i32 worldX, i32 worldY);
    b32 DrawScreenTextImage(const char* name);

    b32 OnStatusBarMove(i32 dock, i32 unused);

    b32 AddGruntz();
    b32 AddObjects();

    b32 UpdateProgressBar(b32 final);
    b32 RemoveInputMessages();

protected:
    b32 LoadLevelAnis(b32 force);

public:
    b32 DrawBanner();

    b32 InitProgressBar();

    b32 ForwardReady();
    void ResetRightClickState();

    b32 DoGameOver();

    b32 SelectCursor(i32 cursorId);

    b32 ProcessGruntzCommand(
        u8 playerIndex,
        u8 unitIndex,
        u8 commandKind,
        u16 targetXOrPlayerIndex,
        u16 targetYOrUnitIndex,
        u8 pickupType,
        u8 unusedScheduleSlot
    );

    b32 CloseLevelOverlay(i32 unused);
    i32 CheckAllWarpStones();
    b32 ResetCursor();

    b32 SetDefeatCountdown(b32 active, i32 durationMs);
    inline void CancelDefeatCountdown();
    b32 CanQuickSave();
    b32 FinishSelectionDrag();

    b32 DrawWorldPresent();

    b32 OpenLevelOverlay(b32 showQuitConfirmation);

protected:
    b32 LoadLevelTiles(b32 force);

    b32 LoadLevelSounds(b32 force);
    b32 LoadLevelImages(b32 force);
    b32 LoadGameImages(b32 force);
    b32 LoadGameSounds(b32 force);
    b32 LoadGameAnis(b32 force);

    b32 LoadGruntzSounds(CMulti* multiplayerSession);

    b32 LoadGruntzImages(CMulti* multiplayerSession);

    b32 LoadGruntzAnis(CMulti* multiplayerSession);

public:
    b32 EnterMode(GameStateId previousState);

protected:
    b32 StartGame();

public:
    b32 CanCreateGrunt(i32 x, i32 y, i32* outX, i32* outY);

    b32 AddEnemyGruntz();

protected:
    b32 SetSoundDelays();

public:
    b32 UnloadGruntz(CMulti* multiplayerSession);

    b32 LoadRequiredCharacterAssets(CMulti* multiplayerSession, b32* loadedAssetGroups);

    b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);

    b32 Save(CArchiver* ar);
    b32 Load(CArchiver* ar);

    CString m_unusedString;
    i32 m_unusedWord;
    b32 m_returnToMenuOnComplete;
    b32 m_completedFinalLevel;
    b32 m_initialFramePending;
    i32 m_unusedPlayFlag;
    i32 m_savedGameTimeMs;

    SaveSlot m_saveSlot;
    i32 m_packetsRcvd;
    i32 m_packetsSent;
    i32 m_rngSeed;

    CGruntzStatusBar* m_statusBar;

    CGruntzChatBox* m_chatBox;

    CTriggerMgr* m_tileTriggers;
    b32 m_statusBarDragActive;
    b32 m_cursorOverStatusBar;
    i32 m_unusedSaved;
    i32 m_selectedCursorId;
    i32 m_cursorId;
    CPoint m_cursorOffset;
    i32 m_selectionAnchorX;
    i32 m_selectionAnchorY;
    b32 m_selectionDragActive;
    CRect m_selectionRect;

    CMiniMap* m_minimap;
    CTimer m_carriedGruntVoiceTimer;

    CTimer m_introMusicTimer;
    b32 m_introMusicComplete;
    CTimer m_syncTiming;
    CPoint m_tileClick;
    b32 m_gruntPlacementActive;
    b32 m_pickupPlacementActive;

    CPtrArray m_startMarkers;

    POINT m_warpStonePositions[WARPSTONE_PIECE_COUNT];

    CPtrArray m_placedObjectCells[4];
    CLevelTimer* m_levelTimer;
    CTimer m_messageBlinkTimer;
    b32 m_messageBlinkVisible;
    i32 m_lastMessageId;
    CString m_messageText;
    void ShowPathPreview(i32 sourceX, i32 sourceY, i32 targetX, i32 targetY, u16 color) {
        m_pathPreviewSource.x = sourceX;
        m_pathPreviewSource.y = sourceY;
        m_pathPreviewDestination.x = targetX;
        m_pathPreviewDestination.y = targetY;
        m_pathPreviewColor = color;
        m_drewThisFrame = true;
    }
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
    CTimer m_defeatCountdownTimer;
    b32 m_defeatCountdownActive;
    i32 m_scrollEdgeActive;
    i32 m_scrollKeysHeld;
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
    i32 m_redrawFrames;
    i32 m_focusPlayerIndex;
    CMidi* m_savedMusicSequence;

protected:
    b32 DrawCursor(CVirtPage* page);

public:
    b32 SetCursor(i32 cursorId, b32 targetValid);
    b32 LoadScrollSpeedOptions();
    b32 LoadGrunt(i32 gruntType, b32 loadAssets, b32 showLoadingText, CMulti* multiplayerSession);
    b32 LoadGrunt(
        CString& resourceGroup,
        b32 loadAssets,
        b32 showLoadingText,
        CMulti* multiplayerSession
    );

    b32 LoadTriggers();
    b32 RandomizePlayerAssignments();
};

extern i32 g_warpX;
extern i32 g_warpY;

GZ_ENUM_CONST_BEGIN(SecretLevel)
    SECRET_LEVEL_OFFSET = 100
GZ_ENUM_CONST_END(SecretLevel)

b32 LayerBlitFrame(CWap* surfaceMgr, CImage* src, i32 x, i32 y, b32 useFront, b32 useColorKey);
i32 InitLevel(i32 levelIndex);
void ActiveWait(u32 ms);

inline CPlay::CPlay() {
    m_returnToMenuOnComplete = false;
    m_completedFinalLevel = false;
    m_unusedPlayFlag = 0;
    m_chatBox = NULL;
    m_levelTimer = NULL;
    m_statusBar = NULL;
    m_tileTriggers = NULL;
    m_cursorSprite = NULL;
    m_cursorSnapSprite = NULL;
    m_unusedSaved = 0;
    m_packetsRcvd = 0;
    m_packetsSent = 0;
    m_selectedCursorId = IDX(CURSOR_POINTER);
    m_cursorId = IDX(CURSOR_NONE);
    m_minimap = NULL;
    m_cursorUsesPlayerTint = false;
    m_defeatCountdownActive = false;
    m_introMusicComplete = true;
    m_redrawFrames = 0;
    m_savedMusicSequence = NULL;
    m_selectionDragActive = false;
    m_statusBarDragActive = false;
    m_playerCommandPending = false;
    m_gruntPlacementActive = false;
    m_pickupPlacementActive = false;
    m_cursorOverStatusBar = false;
    m_cursorTargetValid = false;
}

#endif // SRC_GRUNTZ_CPLAY_H
