#ifndef GRUNTZ_GRUNTZ_GRUNTZMGR_H
#define GRUNTZ_GRUNTZ_GRUNTZMGR_H

#include <rva.h>

#include <DDrawMgr/ColorDepth.h>
#include <Enums.h>
#include <Gruntz/DebugDisplayFlags.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Wwd/WwdObjectType.h>

#include <dplay.h>

GZ_ENUM_FORWARD(GameModeId);

GZ_ENUM_FORWARD(WorldInitReportTag);

GZ_ENUM_FORWARD(MovieId);

class CDialog;

#include <Dsndmgr/MidiManager.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/GruntzPlayer.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/State.h>
#include <Gruntz/String.h>
#include <Image/CImage.h>
#include <Gruntz/SaveGame.h>
#include <Wap32/Wap32.h>

class CGruntzCmdMgr;

class CFileMemBase;

class SoundCueRegistry;

class CImageSetRegistry;

class CImageSet;

class CGameWorld;

struct IDirectPlayLobby;

class CWorldSoundSet;

struct EngObj;
class CFaderMgr;
class CCheatMgr;
class CShadeTableCache;
class CVoiceManager;
class CGameLevel;
class CLightFxMgr;

class CRezMgr;
class CRegMgr;
class CGameText;
class CTriggerMgr;
class CPlay;
class CGameStats;

class CGruntzMgr : public CGameMgr {
public:
    CGruntzMgr();
    virtual ~CGruntzMgr() OVERRIDE;
    virtual i32 Run(CGameWnd*, char*) OVERRIDE;
    virtual i32 IsActive() OVERRIDE;

    virtual void Close() OVERRIDE;
    void FinalizeLevelAndShowResults();
    void OnCheckpointReached();
    void DelayedQuit();

    i32 LaunchPortal(i32 quitAfter);

    i32 LaunchProcessInDir(char* sApp, char* sPath);

    void Post(i32 code);
    i32 OpenBattlezSetup();
    void ReportError(WPARAM wParam, LPARAM lParam);

    void XorLiveObjectFlags(i32 mask);

    RVA(0x00075ad0, 0x4)
    CGruntzMapMgr* GetTileGrid() {
        return m_tileGrid;
    }

    GruntzPlayer& GetPlayer(i32 playerIndex) {
        return m_players[playerIndex];
    }

    CTriggerMgr* GetTriggerMgr() {
        return m_triggerMgr;
    }

    CGruntzCmdMgr* GetCommandMgr() {
        return m_commandMgr;
    }

    void RegisterLevelAssetKeys();
    char GetGruntzDriveLetter();
    i32 IsInPlayState();

    i32 CaptureWorldFile();

    i32 ShowMessageBox(const char* text, u32 type);

    i32 ClearWorldFile();
    i32 InitializeLobbyConnectionSettings();
    CString BuildMoviePath(MovieId movie);

    virtual i32 PerFrameTick() OVERRIDE;

    void RefreshGameClock();
    void HandleAppActivation(b32 active, i32 unused);
    i32 CheckPlayState();
    i32 EnsureStandardVideoMode(b32 save);
    i32 SetVideoMode(i32 w, i32 h, b32 saveMode);

    i32 TryNextResolution();
    i32 TryPreviousResolution();

    i32 ForwardCharToState(i32 charCode, i32 keyData);
    i32 ForwardKeyDownToState(i32 virtualKey, i32 keyData);
    i32 ForwardKeyUpToState(i32 virtualKey, i32 keyData);
    i32 ForwardLButtonDownToState(i32 keyFlags, i32 x, i32 y);
    i32 ForwardLButtonUpToState(i32 keyFlags, i32 x, i32 y);
    i32 ForwardLButtonDblClkToState(i32 keyFlags, i32 x, i32 y);
    i32 ForwardRButtonDownToState(i32 keyFlags, i32 x, i32 y);
    i32 ForwardRButtonUpToState(i32 keyFlags, i32 x, i32 y);
    i32 ForwardRButtonDblClkToState(i32 keyFlags, i32 x, i32 y);
    i32 ForwardMouseMoveToState(i32 keyFlags, i32 x, i32 y);

    CState* GetCurrentState() const {
        return m_curState;
    }
    const RECT* GetViewBounds() const {
        return &m_viewBounds;
    }

    CState* TopState();
    void PushState(CState* s);
    i32 PopTopIfMatches(CState* s);
    void ClearStateStack();
    i32 CheckMovieFileExists();
    CState* FindStateById(GameStateId id);

    i32 GoToNextLevel();
    i32 GoToPrevLevel();
    i32 ToggleObjectLayer();
    i32 ToggleHeightLayer();
    i32 ToggleBaseLayer();
    i32 PollUnlessIdle();
    i32 RejectWorldFileCommand();
    i32 AppendChatMessage(const char* msg);
    i32 ShowToggleMessage(char* itemName, i32 on);

    i32 IsMoviePathValid();
    void ReportWorldStatus(WorldInitReportTag tag);
    i32 ToggleMonolithOverlay();
    i32 CheatRevealTreasures();

    i32 SetGruntColor(CImageSet* sink, const char* key, i32 idx);
    void CheatSkeletonToggle();
    void CheatEclipseToggle();
    i32 WarpCheat();

    typedef i32(__cdecl* ScanCb)(CGameObject* obj, i32 user);
    i32 ScanObjectsInRadius(i32 x, i32 y, i32 radius, WwdObjectType mask, ScanCb cb, i32 user);

    i32 ScanObjectsInRect(i32 offX, i32 offY, RECT* rect, WwdObjectType mask, ScanCb cb, i32 user);
    i32 ConfigureSurfaceColorKey(ColorDepth depth);
    i32 ReinitializeWorldForColorDepth(ColorDepth depth);
    void OnWorldModeLoaded(ColorDepth mode);
    i32 ToggleColorDepth();
    void PauseMusicIfEnabled();
    void ResumeMusicIfEnabled();

    i32 SetAssetRoot(char* path);

    void MuteMusicIfActive(i32 durationMs);
    void RestoreMusicVolumeIfActive(i32 durationMs);

    i32 RegisterSetSkillDebugCmd();

    i32 Rand();
    i32 RandRange(i32 lo, i32 hi);
    MidiManager* GetMidiManager() const {
        return m_midi;
    }

    i32 GetScrollSpeed() const {
        return m_scrollSpeed;
    }
    void SetScrollSpeed(i32 speed) {
        m_scrollSpeed = speed;
    }

    b32 IsEffectsEnabled() const {
        return m_isEffectsEnabled;
    }
    void SetEffectsEnabled(b32 enabled) {
        m_isEffectsEnabled = enabled;
    }

    b32 IsVoiceEnabled() const {
        return m_isVoiceEnabled;
    }
    void SetVoiceEnabled(b32 enabled) {
        m_isVoiceEnabled = enabled;
    }

    i32 GetVoiceVolume() const {
        return m_voiceVolume;
    }
    i32 SetVoiceVolume(i32 v);
    i32 GetSoundVolume() const {
        return m_soundVolume;
    }
    void SetSoundVolume(i32 v);

    void StopAudioPlayback();
    void DeactivateAllPlayers();
    RVA(0x000928c0, 0x23)
    CString GetWorldFileName() {
        return m_strWorldFile;
    }
    i32 AdvanceComputerPlayerTurns();
    i32 InitializeBattlezPlayers();
    void SetTileHandle(i32 x, i32 y, i32 tileHandle);
    i32 LoadLevel(i32 level, b32 forceTransition, i32 unused);
    i32 SwitchToNextState();

    i32 TransitionState(GameStateId stateId, i32 areaArg, b32 keepCurrent, i32 unused);

    void ShowModalMessage(const char* msg);

    i32 RunMfcDialog(class CDialog* dlg, b32 notify);
    i32 FinishLevel(b32 pauseGame, b32 pauseMusic);
    i32 FillSaveInfo(SaveSlot* dst, const char* snapshot);
    CSaveGame* GetSaveGame() const {
        return m_saveGame;
    }
    void SetSaveSlot(SaveSlot* const& slot) {
        m_saveInfoRec = slot;
    }
    b32 IsLoadingSaveGame() const {
        return m_loadingSaveGame;
    }
    void SetLoadingSaveGame(b32 loading) {
        m_loadingSaveGame = loading;
    }

    i32 SaveState(CFileMemBase* ar);
    i32 LoadState(CFileMemBase* ar);

    RECT* GetRect(RECT* out);

    i32 ResolveLevelChecksum(
        b32 useDirectLevelReference,
        b32 isBattlez,
        b32 isCustom,
        i32 levelId,
        CString levelName
    );
    void CommitSinglePlayerProgress();

    i32 SerializeGameState(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload);
    void RecomputeViewScale();

    i32 MakeRezPath();

    i32 HandleDebugPosition();

    CString GetRezPath();

    void SetGameClock(i32 now, i32 delta, i32 abs);
    void ResetClockGlobals();
    i32 UpdateGameplayInput();
    void SetSoundEnabled(b32 enabled);
    i32 ApplySavedVideoMode();
    i32 PaintCurrentState();
    void OnMusicMuteBegin();
    void OnMusicMuteEnd();
    void OnMusicFadeStep(i32 value);
    i32 PlayLogoMovie();

    CPlay* PickPlayOrPausedState();
    CState* PickPausedThenPlayState();

    i32 RunModalDialog(const char* tmpl, DLGPROC dlgProc, b32 notify);

    virtual i32 HandleCommand(i32 notifyCode, GruntzCommandId nID, i32 lParam) OVERRIDE;

    void SetMusicEnabled(b32 enabled);
    i32 RunLoadGameDialog();
    i32 Quicksave();

    i32 Quickload();
    i32 RunDebugGruntTypeDialog();

    i32 SetInactivePlayerName(
        i32 slot,
        i32 unusedB,
        i32 unusedC,
        i32 unusedD,
        i32 unusedE,
        const CString& val,
        i32 unusedG
    );
    i32 CountActivePlayers(b32 includeComputerPlayers);

    GruntzPlayer* FindPlayerByNetworkId(i32 networkPlayerId);
    i32 ResetPlayerSlot(i32 slot);
    void ResetAllPlayerSlots();
    i32 IsStandardVideoMode();
    i32 DebugJumpLevel();
    i32 PostSlotCommandB1(i32 slot);
    i32 PostSlotCommandB6(i32 slot);

    i32 RunSaveGameDialog();

    i32 IsBattlezMapFile(CString path);

    i32 PlayMovieEntry(i32 entryId);

    i32 LaunchWebBrowser(char* url);

    tagSIZE GetModeSize() {
        return m_modeSize;
    }

    RVA(0x00020f20, 0x4)
    CCheatMgr* CheatMgr() {
        return m_cheatMgr;
    }

    b32 GetEasyMode() const {
        return m_isEasyMode;
    }
    void SetEasyMode(b32 easyMode) {
        m_isEasyMode = easyMode;
    }

    CGameStats* GetGameStats() const {
        return m_gameStats;
    }

    CLightFxMgr* GetLightFxMgr() const {
        return m_lightFxMgr;
    }

    GameModeId GetGameMode() const {
        return m_gameMode;
    }

    void SetGameMode(GameModeId mode) {
        m_gameMode = mode;
    }

    b32 IsCustomLevel() const {
        return m_isCustomLevel;
    }

    b32 IsBuiltInBattlezLevel() const {
        return m_isBuiltInBattlezLevel;
    }

    void SetBuiltInBattlezLevel(b32 builtIn) {
        m_isBuiltInBattlezLevel = builtIn;
    }

    CGameWorld* const& World() {
        return m_world;
    }

    CVoiceManager* VoiceMgr() {
        return m_voiceManager;
    }

    CGruntPaletteTable* GruntPalettes() {
        return m_gruntPalettes;
    }

    CRezMgr* ResourceArchive() {
        return m_resourceArchive;
    }

    CGameText* ChatLog() {
        return m_chatLog;
    }

    CState* m_curState;
    CGameWorld* m_world;

    CRezMgr* m_resourceArchive;

    CRegMgr* m_settings;

    // @identity-TODO
    // Current source only zeroes and deletes this slot; a retail write or allocation
    // site is needed to prove its concrete type.
    CObject* m_reserved3c; // owned slot; deleted in teardown, never allocated
    CFaderMgr* m_faderMgr;
    CCheatMgr* m_cheatMgr;

    MidiManager* m_midi;
    // @identity-TODO: initialized to zero; no reader identifies this word.
    i32 m_reserved4c;
    CShadeTableCache* m_shadeCache;

    CWorldSoundSet* m_worldSounds;

    CSaveGame* m_saveGame;

    CGameText* m_chatLog;
    CVoiceManager* m_voiceManager;

    // @identity-TODO: initialized to zero; no reader identifies this word.
    i32 m_reserved64;
    CTriggerMgr* m_triggerMgr;
    CGruntzCmdMgr* m_commandMgr;
    CGruntzMapMgr* m_tileGrid;

    CGruntPaletteTable* m_gruntPalettes;

    CLightFxMgr* m_lightFxMgr;

    CGameStats* m_gameStats;
    i32 m_numRuns;
    i32 m_numMovies;
    ColorDepth m_colorDepth;
    tagSIZE m_modeSize;
    tagSIZE m_savedModeSize;
    i32 m_lobbyResult;
    b32 m_lobbyProbed;
    b32 m_delayedQuitPending;
    // @identity-TODO: initialized to zero; no reader identifies this word.
    i32 m_reserveda8;
    b32 m_modalBusy;
    b32 m_renderSuspended;

    // @identity-TODO: construction and lobby startup only zero this word.
    i32 m_reservedb4;
    b32 m_isCheckpointPrompts;
    SaveSlot* m_saveInfoRec;
    struct IDirectPlayLobby* m_lobby;

    LPDPLCONNECTION m_connSettings;
    CString m_strWorldFile;
    // @identity-TODO: initialized to 30; no consumer proves a timer or count role.
    i32 m_reservedcc;
    char m_driveLetter;
    b32 m_driveLetterProbed;
    CPtrArray m_stateStack;

    CString m_strRezPath;

    CString m_strMoviePath;
    b32 m_inGameDir;
    b32 m_haveRez;
    b32 m_haveMoviez;
    b32 m_isVoiceEnabled;
    b32 m_isAmbientEnabled;
    b32 m_isInterlaced;
    b32 m_isHighDetail;
    b32 m_isEffectsEnabled;
    b32 m_loadingSaveGame;
    b32 m_isEasyMode;

    i32 m_soundVolume;

    i32 m_voiceVolume;

    i32 m_scrollSpeed;

    b32 m_isBuiltInBattlezLevel;
    b32 m_isBuiltInMultiplayerLevel;
    b32 m_isCustomLevel;
    GameModeId m_gameMode;
    i32 m_computerPlayerCount;
    RECT m_viewBounds;
    GruntzPlayer m_players[4];
};

extern i32 g_roundStartTimeMs;

i32 RestoreGameGraphics();

extern b32 g_monolithOverlayVisible;

extern char g_msgScratch[256];

extern u32 g_gruntDestruction;
extern u32 g_gruntCreation;
extern u32 g_gooPuddlez;
extern u32 g_explosionz;
extern u32 g_resolutionChanged;

extern DebugDisplayFlags g_debugDisplayFlags;

extern i32 g_warpX;
extern i32 g_warpY;

CString RunCustomWorldDialog(HWND parent, CString* out);
i32 __stdcall LaunchPortalExe(char* outPath);

char GetGruntzDriveLetter();
void ResetPlayerColorAvailability();

BOOL CALLBACK SetSkillLevelDialogProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK WarpDialogProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK PsycheDialogProc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK JumpLevelDialogProc(HWND, UINT, WPARAM, LPARAM);

#endif // GRUNTZ_GRUNTZ_GRUNTZMGR_H
