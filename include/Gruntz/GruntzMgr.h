#ifndef GRUNTZ_GRUNTZ_GRUNTZMGR_H
#define GRUNTZ_GRUNTZ_GRUNTZMGR_H

#include <rva.h>

#include <DDrawMgr/ColorDepth.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/DebugDisplayFlags.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Wap/SoundMgr.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Wap/Wap.h>
#include <Wwd/WwdObjectType.h>

#include <dplay.h>

GZ_ENUM_FORWARD(GameModeId);

GZ_ENUM_FORWARD(WorldInitReportTag);

GZ_ENUM_FORWARD(MovieId);

class CDialog;

#include <Wwd/WorldMgr.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/GruntPaletteTable.h>
// The managers' headers stand in the order of retail's inline destructors: cl emits
// the inline members of a unit as their classes are defined (include-order-pinned.tsv).
#include <Gruntz/SaveMgr.h>
#include <Gruntz/CommandMgr.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntzMapMgr.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/CheatMgr.h>
#include <Gruntz/AmbientSoundMgr.h>
#include <Gruntz/ChatMgr.h>
#include <DinMgr2/DirectInputMgr.h>
#include <MidiMgr/MidiMgr.h>
#include <Gruntz/State.h>
#include <Gruntz/String.h>
#include <Wap/CImage.h>
#include <Wap32/TileGeometry.h>
#include <Wap32/Wap32.h>

class CArchiver;

class CSoundMgr;

class CImageSetMgr;

class CImageSet;

class CWap;

struct IDirectPlayLobby;

struct EngObj;
class CFaderMgr;
class CShadeTableCache;
class CWorldMgr;
class CLightMgr;

class CRezMgr;
class CRegMgr;
class CPlay;
class CStatsMgr;

extern i32 g_nAttractScreens;

class CGruntzMgr : public CGameMgr {
public:
    CGruntzMgr();
    virtual ~CGruntzMgr() OVERRIDE;
    virtual b32 Init(CGameWnd*, const char*) OVERRIDE;
    RVA(0x00083300, 0x17)
    virtual b32 IsValid() OVERRIDE {
        if (m_world) {
            if (m_curState) {
                return true;
            }
        }
        return false;
    }

    virtual void Term() OVERRIDE;
    void FinalizeLevelAndShowResults();
    void DoCheckpointDialog();
    void Exit();

    b32 GetPortalPath(char* path);
    b32 LaunchPortal(b32 quitAfter);

    b32 LaunchApp(const char* sApp, const char* sPath);

    void StartLevel(i32 level);
    b32 DoBattlezLevel();
    void ReportError(WPARAM wParam, LPARAM lParam);

    void ToggleDrawFlags(unsigned long flags);

    RVA(0x00075ad0, 0x4)
    CGruntzMapMgr* GetMapMgr() {
        return m_mapMgr;
    }

    CPlayerSlot& GetPlayer(i32 playerIndex) {
        return m_players[playerIndex];
    }

    ColorTint GetPlayerColor(i32 playerIndex) {
        VERIFY(playerIndex >= 0 && playerIndex < PLAYER_SLOT_COUNT);
        return m_players[playerIndex].GetColor();
    }

    CGruntMgr* GetGruntMgr() {
        return m_gruntMgr;
    }

    CGrunt* FindGrunt(const GruntIdentity& identity) {
        return GetGruntMgr()->UnitAt(identity.m_playerIndex, identity.m_unitIndex);
    }

    CCommandMgr* GetCommandMgr() {
        return m_commandMgr;
    }

    void DumpMemoryStats();
    char GetCdRomDriveLetter();
    b32 IsInPlayState();

    b32 DoExternalLevel();

    i32 ShowMessage(const char* text, u32 type);

    b32 DoRandomLevel();
    b32 IsLobbyLaunch();
    CString GetDvdMoviePath(i32 movieId);

    virtual b32 OnUpdate() OVERRIDE;

    void ResetGameTime();
    void OnActivateApp(b32 active, unsigned long unused);
    b32 IsPlayState();
    b32 DefVideoResolution(b32 save);
    b32 SetVideoResolution(i32 width, i32 height, b32 save);

    b32 IncVideoResolution();
    b32 DecVideoResolution();

    b32 OnChar(i32 charCode, long keyData);
    b32 OnKeyDown(i32 virtualKey, long keyData);
    b32 OnKeyUp(i32 virtualKey, long keyData);
    b32 OnLButtonDown(u16 keyFlags, i32 x, i32 y);
    b32 OnLButtonUp(u16 keyFlags, i32 x, i32 y);
    b32 OnLButtonDblClick(u16 keyFlags, i32 x, i32 y);
    b32 OnRButtonDown(u16 keyFlags, i32 x, i32 y);
    b32 OnRButtonUp(u16 keyFlags, i32 x, i32 y);
    b32 OnRButtonDblClick(u16 keyFlags, i32 x, i32 y);
    b32 OnMouseMove(u16 keyFlags, i32 x, i32 y);

    CState* GetCurrentState() const {
        return m_curState;
    }
    RECT* GetViewBounds() {
        return &m_viewBounds;
    }

    CState* GetPrevState();
    void AddPrevState(CState* state);
    b32 RemovePrevState(CState* state);
    void TermPrevStates();
    b32 CanPlayMovies();
    CState* FindState(i32 stateId);

    b32 SetNextGameLevel();
    b32 SetPreviousGameLevel();
    b32 ToggleTopPlane();
    b32 ToggleMiddlePlane();
    b32 ToggleBottomPlane();
    b32 ToggleUploading();
    b32 DoExternalWorld();
    b32 AddChatText(const char* msg);
    b32 AddChatStateText(char* itemName, b32 on);

    b32 ExistFecMoviez();
    void ReportWorldStatus(WorldInitReportTag tag);
    b32 DoMonolithLogoCheat();
    b32 DoDevHeadsCheat();

    b32 SetTreasureImage(CImageSet* devHeads, const char* treasureKey, i32 headIndex);
    void DoSpookyGruntz();
    void DoShadowGruntz();
    b32 WarpToPosition();

    typedef i32(__cdecl* ScanCb)(CDynamic* obj, i32 user);
    i32 ScanObjectsInRadius(i32 x, i32 y, i32 radius, WwdObjectType mask, ScanCb cb, i32 user);

    i32 ScanObjectsInRect(i32 offX, i32 offY, RECT* rect, WwdObjectType mask, ScanCb cb, i32 user);
    b32 ConfigureSurfaceColorKey(ColorDepth depth);
    b32 SetDepth(i32 depth);
    void OnWorldModeLoaded(ColorDepth mode);
    b32 ToggleColorDepth();
    void PauseMusicIfEnabled();
    void ResumeMusicIfEnabled();

    b32 SetAssetRoot(char* path);

    void FadeOutMusic(unsigned long durationMs);
    void FadeInMusic(unsigned long durationMs);

    b32 DoSetSkillDialog();

    RVA(0x0000cd00, 0x46)
    i32 GetRandomNumber() {
        static long s_holdrand = timeGetTime();
        return (((s_holdrand = s_holdrand * 214013L + 2531011L) >> 16) & 0x7fff);
    }
    RVA(0x00019f50, 0xb2)
    i32 GetRandomNumber(i32 lo, i32 hi) {
        if (hi - lo + 1 == 0) {
            if (GetRandomNumber() & 1) {
                return lo;
            }
            return hi;
        }
        return lo + GetRandomNumber() % (hi - lo + 1);
    }
    CMidiMgr* GetMidiMgr() const {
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
    void SetMasterVoiceVolume(i32 volume);
    i32 GetSoundVolume() const {
        return m_soundVolume;
    }
    void SetMasterSoundVolume(i32 volume);

    b32 HandleCheat(GruntzCommandId command);
    void PlaySoundInView(const char* key, i32 x, i32 y) {
        if (::PtInRect(GetViewBounds(), x, y)) {
            World()->GetSoundMgr()->PlaySound(key);
        }
    }

    void PlaySoundAtTile(const char* key, i32 tileX, i32 tileY) {
        if (::PtInRect(
                GetViewBounds(),
                (tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                (tileY << TILE_SHIFT_PX) + TILE_HALF_PX
            )) {
            World()->GetSoundMgr()->PlaySound(key);
        }
    }

    void PlayVoiceAt(CGrunt* grunt, i32 cue, i32 x, i32 y) {
        if (::PtInRect(World()->GetLevel()->GetMainPlane()->GetPlaneViewRect(), x, y)) {
            GetVoiceMgr()->PlayVoice(
                grunt,
                cue,
                VOICE_ANY_VARIANT,
                false,
                VOICE_DEFAULT_PRIORITY,
                VOICE_DEFAULT_PERCENT
            );
        }
    }

    void StopAudio();
    void ResetPlayers();
    RVA(0x000928c0, 0x23)
    CString GetExternalWorld() {
        return m_strWorldFile;
    }
    b32 UpdateBattlez();
    b32 SetupBattlez();
    RVA(0x00111ec0, 0x37)
    void ChangeTile(i32 x, i32 y, i32 tileHandle) {
        CPlane* plane = World()->GetLevel()->GetMainPlane();
        plane->SetValue(x, y, tileHandle);
        GetMapMgr()->ComputeCellFlags(x, y, tileHandle);
    }
    b32 SetGameLevel(i32 level, b32 forceTransition, i32 unused);
    b32 SetPrevGameState();

    b32 SetGameState(i32 stateId, i32 level, b32 keepCurrent, i32 unused);

    void DisplayMessage(const char* msg);

    i32 DoDialogMFC(CDialog* dlg, b32 notify);
    b32 Pause(b32 pauseGame, b32 pauseMusic);
    b32 FillSaveInfo(SaveSlot* slot, const char* name);
    CSaveMgr* GetSaveMgr() const {
        return m_saveMgr;
    }
    void SetSaveSlot(SaveSlot* const& slot) {
        m_saveSlot = slot;
    }
    b32 IsLoadingSaveGame() const {
        return m_loadingSaveGame;
    }
    void SetLoadingSaveGame(b32 loading) {
        m_loadingSaveGame = loading;
    }

    b32 Save(CArchiver* ar);
    b32 Load(CArchiver* ar);

    RECT GetViewRect();

    unsigned long GetLevelCRC(
        b32 useDirectLevelReference,
        b32 isBattlez,
        b32 isCustom,
        i32 levelId,
        CString levelName
    );
    void UpdateStats();

    b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);
    void RecomputeViewScale();

    b32 MakeRezPath();

    b32 SetDebugPosition();

    CString GetRezPath();

    void SetTimes(unsigned long now, unsigned long delta, unsigned long abs);
    void ClearCheats();
    b32 UpdatePlayerControls();
    void SetSound(b32 enabled);
    b32 RestoreVideoResolution();
    b32 OnPaint();
    void OnMusicMuteBegin();
    void OnMusicMuteEnd();
    void OnMusicFadeStep(i32 value);
    b32 PlayLogoMovie();

    CPlay* FindPlayState();
    CState* GetCurState();

    i32 DoDialog(const char* tmpl, DLGPROC dlgProc, b32 notify);

    virtual b32 OnCommand(u16 notifyCode, u32 nID, long lParam) OVERRIDE;

    void SetMusic(b32 enabled);
    b32 DoLoadDialog();
    b32 DoQuickSave();

    b32 DoQuickLoad();
    b32 SetGruntType();

    b32 SetInactivePlayerName(
        i32 slot,
        i32 unusedB,
        i32 unusedC,
        i32 unusedD,
        i32 unusedE,
        const CString& val,
        i32 unusedG
    );
    i32 GetNumPlayersPlaying(b32 includeComputerPlayers);

    CPlayerSlot* FindPlayerByNetworkId(i32 networkPlayerId);
    b32 RemovePlayer(u32 slot);
    void RemoveAllPlayers();
    b32 IsDefVideoResolution();
    b32 DoJumpLevelDialog();
    b32 PostAddPlayerCommand(i32 player);
    b32 PostMenuPlayerCommand(i32 player);

    b32 DoSaveDialog();

    b32 IsCustomBattlezLevel(CString path);

    b32 PlayMovie(i32 entryId);

    b32 BrowseWeb(const char* url);

    tagSIZE GetModeSize() {
        return m_modeSize;
    }

    RVA(0x00020f20, 0x4)
    CCheatMgr* GetCheatMgr() {
        return m_cheatMgr;
    }

    b32 GetEasyMode() const {
        return m_isEasyMode;
    }
    b32 IsEasyMode() const {
        return GetEasyMode() != false && GetGameMode() == GAMEMODE_QUESTZ;
    }
    void SetEasyMode(b32 easyMode) {
        m_isEasyMode = easyMode;
    }

    CAmbientSoundMgr* GetAmbientSoundMgr() const {
        return m_ambientSoundMgr;
    }
    i32 GetTitleNumber() const {
        return m_numRuns % g_nAttractScreens + 1;
    }
    CRegMgr* GetSettings() const {
        return m_settings;
    }
    b32 IsHighDetail() const {
        return m_isHighDetail;
    }
    void SetHighDetail(b32 isHighDetail) {
        m_isHighDetail = isHighDetail;
    }
    CShadeTableCache* GetShadeCache() const {
        return m_shadeCache;
    }
    void SetModalBusy(b32 modalBusy) {
        m_modalBusy = modalBusy;
    }
    b32 IsBuiltInMultiplayerLevel() const {
        return m_isBuiltInMultiplayerLevel;
    }
    void SetBuiltInMultiplayerLevel(b32 isBuiltInMultiplayerLevel) {
        m_isBuiltInMultiplayerLevel = isBuiltInMultiplayerLevel;
    }
    void SetLobbyLaunch(b32 isLobbyLaunch) {
        m_isLobbyLaunch = isLobbyLaunch;
    }
    IDirectPlayLobby* GetLobby() const {
        return m_lobby;
    }
    LPDPLCONNECTION GetConnSettings() const {
        return m_connSettings;
    }
    void SetCustomLevel(b32 isCustomLevel) {
        m_isCustomLevel = isCustomLevel;
    }
    CFaderMgr* GetFaderMgr() const {
        return m_faderMgr;
    }
    void SetCheckpointPrompts(b32 checkpointPrompts) {
        m_checkpointPrompts = checkpointPrompts;
    }

    CStatsMgr* GetStatsMgr() const {
        return m_statsMgr;
    }

    CLightMgr* GetLightMgr() const {
        return m_lightMgr;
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

    CWap* World() {
        return m_world;
    }

    CVoiceMgr* GetVoiceMgr() {
        return m_voiceMgr;
    }

    CGruntPaletteTable* GruntPalettes() {
        return m_gruntPalettes;
    }

    CRezMgr* GetRezMgr() {
        return m_resourceArchive;
    }

    CChatMgr* GetChatMgr() {
        return m_chatMgr;
    }

    CState* m_curState;
    CWap* m_world;

    CRezMgr* m_resourceArchive;

    CRegMgr* m_settings;

    CObject* m_unusedManager;
    CFaderMgr* m_faderMgr;
    CCheatMgr* m_cheatMgr;

    CMidiMgr* m_midi;
    i32 m_unusedZero1;
    CShadeTableCache* m_shadeCache;

    CAmbientSoundMgr* m_ambientSoundMgr;

    CSaveMgr* m_saveMgr;

    CChatMgr* m_chatMgr;
    CVoiceMgr* m_voiceMgr;

    i32 m_unusedZero2;
    CGruntMgr* m_gruntMgr;
    CCommandMgr* m_commandMgr;
    CGruntzMapMgr* m_mapMgr;

    CGruntPaletteTable* m_gruntPalettes;

    CLightMgr* m_lightMgr;

    CStatsMgr* m_statsMgr;
    i32 m_numRuns;
    i32 m_numMovies;
    ColorDepth m_colorDepth;
    tagSIZE m_modeSize;
    tagSIZE m_savedModeSize;
    b32 m_isLobbyLaunch;
    b32 m_lobbyProbed;
    b32 m_delayedQuitPending;
    i32 m_unusedZero3;
    b32 m_modalBusy;
    b32 m_renderSuspended;

    i32 m_unusedLobbyFlag;
    b32 m_checkpointPrompts;
    SaveSlot* m_saveSlot;
    struct IDirectPlayLobby* m_lobby;

    LPDPLCONNECTION m_connSettings;
    CString m_strWorldFile;
    i32 m_unusedThirty;
    char m_driveLetter;
    b32 m_driveLetterProbed;
    CPtrArray m_stateStack;

    CString m_strRezPath;

    CString m_strMoviePath;
    b32 m_runsFromCd;
    b32 m_rezOnCd;
    b32 m_moviezOnCd;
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
    CPlayerSlot m_players[4];
};

extern CGruntzMgr* g_pGruntzMgr;
extern CWinApp theApp;

extern CString g_strAreaNames[8];

extern CString g_sDebug1;
extern CString g_sDebug2;
extern CString g_sDebug3;
extern CString g_sDebug4;
extern CString g_sDebug5;
extern CString g_sDebug6;
extern CString g_sDebug7;
extern CString g_sDebug8;

inline void CGrunt::PlayVoiceInView(i32 tag) {
    CGruntzMgr* reg = g_pGruntzMgr;
    if (::PtInRect(
            reg->World()->GetLevel()->m_mainPlane->GetPlaneViewRect(),
            m_object->m_screenX,
            m_object->m_screenY
        )) {
        reg->GetVoiceMgr()->PlayVoice(
            this,
            tag,
            VOICE_ANY_VARIANT,
            false,
            VOICE_DEFAULT_PRIORITY,
            VOICE_DEFAULT_PERCENT
        );
    }
}

inline void CGrunt::PlayGruntVoiceInView(i32 cue) {
    CGruntzMgr* reg = g_pGruntzMgr;
    if (::PtInRect(
            reg->World()->GetLevel()->m_mainPlane->GetPlaneViewRect(),
            m_object->m_screenX,
            m_object->m_screenY
        )) {
        reg->GetVoiceMgr()->PlayGruntVoice(
            this,
            cue,
            VOICE_ANY_VARIANT,
            VOICE_DEFAULT_PRIORITY,
            VOICE_DEFAULT_PERCENT
        );
    }
}

inline void BlockQuestzExitArea(CGrunt* grunt) {
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
        grunt->m_blockedMask |= IDX(CELL_FLAG_EXIT_AREA);
    }
}

inline void CGrunt::ResetToyMovement() {
    ResetBlockedMask();
    BlockQuestzExitArea(this);
    m_passableMask = 0;
}

b32 RestoreGameGraphics();

extern GruntDeathType g_areaPitDeath;
extern GruntDeathType g_nHazardDeath;

extern i32 g_rezSync;
extern i32 g_gameVersion;
extern i32 g_cfgWord;
extern GUID g_dplayAppGuid;

extern b32 g_disableAudio;
extern b32 g_disableSound;
extern b32 g_disableMusic;
extern b32 g_disableJoystick;
extern b32 g_disableSoundFonts;
extern b32 g_disableDirectVideo;
extern b32 g_enableHqMovie;
extern b32 g_enableTriple;
extern b32 g_enableHiColor;
extern b32 g_enableTrueColor;
extern b32 g_enableEmulation;

extern b32 g_isSecretLevel;
extern i32 g_battlezTurnPlayerIndex;

extern b32 g_gruntDestruction;
extern b32 g_gruntCreation;
extern b32 g_gooPuddlez;
extern b32 g_traitorMode;
extern b32 g_explosionz;

extern GZ_ENUM_STORAGE(DebugDisplayFlags, u32) g_debugDisplayFlags;

CString Custom_GetWorldFile(HWND parent, CString* out);

char CD_GetDriveLetterWithGame();

BOOL CALLBACK Debug_SkillDlg(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK Debug_PositionDlg(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK PsycheDlg(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK Debug_JumpLevelDlg(HWND, UINT, WPARAM, LPARAM);

#endif // GRUNTZ_GRUNTZ_GRUNTZMGR_H
