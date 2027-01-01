#ifndef GRUNTZ_GRUNTZ_CMULTI_H
#define GRUNTZ_GRUNTZ_CMULTI_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/BattlezDifficulty.h>
#include <Gruntz/DrawText.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/MultiMgr.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayerSlot.h>
#include <NetMgr/NetMgr.h>

#include <dplay.h>

class CGruntzMgr;
class CPlayer;
class CPlayerSlot;
class CSession;
struct CNetGameSettingsPacket;
struct CNetMsg;
struct CNetPlayerRegistrationPacket;
struct CNetPlayerTablePacket;
struct CNetPlayerUpdatePacket;
class CNetService;
struct CNetVersionPacket;

GZ_ENUM_CONST_BEGIN(NetSentinels)
    NET_SERVICE_NONE = 999,
    NET_PLAYER_ID_NONE = -999,
    NET_PREFERRED_PLAYER_INDEX_ANY = 99
GZ_ENUM_CONST_END(NetSentinels)

GZ_ENUM_CONST_BEGIN(MultiTiming)
    MULTI_FRAME_MS = 33,
    MULTI_POLL_SLEEP_MS = 50,
    MULTI_RESEND_MS = 5000,
    MULTI_LATE_PLAYER_MS = 5000,
    MULTI_DEAD_PLAYER_MS = 10000,
    MULTI_VERIFY_TIMEOUT_MS = 15000,
    MULTI_SETTINGS_TIMEOUT_MS = 60000,
    MULTI_START_TIMEOUT_MS = 120000
GZ_ENUM_CONST_END(MultiTiming)

GZ_ENUM_CONST_BEGIN(MultiDialogId)
    IDC_NET_LIST = 0x3fc,
    IDC_NET_PLAYER_NAME = 0x51b,
    IDC_NET_GAME_NAME = 0x51c,
    MULTI_JOIN_TIMER = 1
GZ_ENUM_CONST_END(MultiDialogId)

GZ_ENUM_CONST_BEGIN(MultiStringId)
    IDS_CANT_GET_GAME_SETTINGS = 0x8022
GZ_ENUM_CONST_END(MultiStringId)

class CMulti : public CPlay {
public:
    CMulti() {
        m_multiMgr = NULL;
        m_netMgr = NULL;
        m_savedEffectsEnabled = true;
        m_usesCustomLevel = false;
        m_dynCmdDelay = true;
    }
    RVA(0x0008d270, 0x124)
    virtual ~CMulti() OVERRIDE {
        CMulti::Term();
    }

    virtual b32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;
    virtual void Term() OVERRIDE;
    RVA(0x0008d1e0, 0x6)
    virtual i32 GetType() OVERRIDE {
        return GAMESTATE_MULTI;
    }
    virtual b32 OnUpdate() OVERRIDE;
    virtual b32 OnEnter(i32 previousState) OVERRIDE;
    virtual b32 OnExit(i32 nextState) OVERRIDE;
    virtual b32 OnChar(i32 charCode, long keyData) OVERRIDE;
    virtual b32 OnNextLevel() OVERRIDE;
    RVA(0x0008d200, 0x3)
    virtual i32 UnusedPlayQuery() OVERRIDE {
        return 0;
    }
    RVA(0x0008d220, 0xa)
    virtual i32 GetGameFrameNumber() OVERRIDE {
        return m_multiMgr->GetGameFrame();
    }
    virtual b32 SetLevel(i32 level, i32 unused) OVERRIDE;

private:
    virtual void TermLevel() OVERRIDE;
    virtual void UpdateUserInput() OVERRIDE;

public:
    CGruntzMgr* Mgr() {
        return m_mgr;
    }
    CMultiMgr* MultiMgr() {
        return m_multiMgr;
    }

    b32 SetupNetworkConnection();
    b32 SetupLobbyConnection();
    void Close();

private:
    CNetService* SelectNetworkService();

public:
    b32 HostLobbySession();
    b32 JoinLobbySession();
    CSession* CreateSession();
    static void FillSessionList(HWND hList, CNetMgr* manager);
    b32 OnJoinConfirm(HWND hDlg);
    void SaveDelaySettings();
    b32 UpdateLocalPlayer();
    b32 RestartLevel(i32 level);
    b32 CreateHostPlayer(
        void* hostToken,
        const char* name,
        ColorTint color,
        i32 cmdDelay,
        i32 resendDelay,
        i32 unused6,
        i32 unused7,
        i32 unused8
    );

    RVA(0x000b7a90, 0x23)
    CString GetSessionName() {
        return m_sessionName;
    }
    void SetSessionName(CString s);
    RVA(0x000b7ad0, 0x23)
    CString GetPlayerName() {
        return m_playerName;
    }
    void SetPlayerName(CString s);
    RVA(0x000b6090, 0x23)
    CString GetLevelName() {
        return m_builtInLevelName;
    }
    RVA(0x000b60d0, 0x23)
    CString GetCustomLevelName() {
        return m_customLevelName;
    }
    b32 IsHost() const {
        return m_isHost;
    }
    b32 IsGameStarted() const {
        return m_gameStarted;
    }
    void SetRoundComplete(b32 roundComplete) {
        m_roundComplete = roundComplete;
    }
    b32 IsPollAborted() const {
        return m_pollAbort;
    }
    b32 IsWaitDialogReplyReceived() const {
        return m_waitDialogReplyReceived;
    }
    i32 GetWaitDialogReply() const {
        return m_waitDialogReply;
    }
    b32 IsSessionTerminated() const {
        return m_sessionTerminated;
    }
    b32 UsesCustomLevel() const {
        return m_usesCustomLevel;
    }
    CNetMgr* GetNetMgr() const {
        return m_netMgr;
    }
    b32 IsLobbyLaunch() const {
        return m_lobbyLaunch;
    }
    b32 IsDynCmdDelay() const {
        return m_dynCmdDelay;
    }
    i32 GetLocalPlayerId() const {
        return m_localPlayerId;
    }
    CPlayer* GetLocalPlayer() const {
        return m_localPlayer;
    }
    b32 IsColorSelectionRejected() const {
        return m_colorSelectionRejected;
    }
    void SetColorSelectionRejected(b32 colorSelectionRejected) {
        m_colorSelectionRejected = colorSelectionRejected;
    }
    b32 IsRemovedByHost() const {
        return m_removedByHost;
    }
    b32 IsGameClosed() const {
        return m_gameClosed;
    }
    b32 IsGameFull() const {
        return m_gameFull;
    }
    b32 IsVersionMismatch() const {
        return m_versionMismatch;
    }
    b32 AreGameSettingsUpdated() const {
        return m_gameSettingsUpdated;
    }
    b32 DoLevelChecksumsMatch() const {
        return m_levelChecksumsMatch;
    }

    RVA(0x000c4e00, 0x7)
    i32 GetCmdDelay() {
        return m_cmdDelay;
    }
    RVA(0x000c4e20, 0x7)
    i32 GetResendDelay() {
        return m_resendDelay;
    }

    void ResetFrameTiming() {
        m_sendCountdownMs = 0;
        m_lastFrameTimeMs = timeGetTime();
        m_frameDeltaMs = 0;
        m_unusedTime2 = 0;
        m_unusedTime1 = 0;
        m_accumTime = 0;
        m_lastFrameSyncTime = timeGetTime();
    }

private:
    b32 UpdateGameFrame();

public:
    void DrawGameFrame();
    b32 FrameSyncWait();

    i32 DoDialog(const char* tmpl, DLGPROC handler, b32 notify);
    void DoPauseDialog();
    void DoOptionzDialog();
    void DoOutOfSyncDialog();
    void DoDropPlayer();
    void DoDropPlayerDialog();
    void DisplayError(const char* message, i32 code);
    void DisplayError(u32 stringId, i32 code);
    void DisplayDirectPlayError(i32 code);

    i32 ReceiveMessages();
    b32 ProcessMessage(unsigned long senderId, void* packet, unsigned long packetSize);
    b32 ProcessSystemMessage(void* message, unsigned long messageSize);

    b32 SendToOthers(unsigned long messageId, unsigned long flags);
    b32 SendDataToOthers(CNetMsg* packet, unsigned long flags);
    b32 SendDataToOthers(unsigned long messageId, unsigned long value, unsigned long flags);
    b32 SendDataToOthers(void* packet, unsigned long packetSize, unsigned long flags);
    b32 SendToPlayer(CPlayer* recipient, unsigned long messageId, unsigned long flags);
    b32 SendToPlayer(unsigned long recipientId, unsigned long messageId, unsigned long flags);
    b32 SendDataToPlayer(CPlayer* recipient, CNetMsg* packet, unsigned long flags);
    b32 SendDataToPlayer(
        CPlayer* recipient,
        unsigned long messageId,
        unsigned long value,
        unsigned long flags
    );
    b32 SendDataToPlayer(
        CPlayer* recipient,
        void* packet,
        unsigned long packetSize,
        unsigned long flags
    );
    b32 SendDataToPlayer(
        unsigned long recipientId,
        unsigned long messageId,
        unsigned long value,
        unsigned long flags
    );

    void SendKeepAliveMessage();
    b32 SendChatMessage(char* text, b32 prefixPlayerName, b32 echoLocally, HWND edit);
    void AppendEditLine(HWND edit, const char* str);
    b32 SendPause();
    b32 SendExitOptionz();
    b32 OnPause();

    b32 HandlePlayerCreated(LPDPMSG_CREATEPLAYERORGROUP message);
    b32 RemovePlayer(unsigned long playerId);
    void OnDropPlayer(unsigned long playerId);
    b32 DropLobbyPlayer(i32 slotIndex);
    b32 DeactivatePlayer(i32 slotIndex);
    b32 ResetPlayerCommands(i32 playerId);
    b32 RegisterLocalPlayer(
        const char* name,
        ColorTint color,
        i32 preferredPlayerIndex,
        i32 networkPlayerId
    );
    b32 RegisterPlayer(
        const char* name,
        ColorTint color,
        b32 humanControlled,
        BattlezDifficulty difficulty,
        i32 preferredPlayerIndex,
        i32 networkPlayerId
    );
    b32 RegisterPlayerFromPacket(CNetPlayerRegistrationPacket* packet);
    b32 SendPlayerTable(CPlayer* recipient);
    b32 ApplyPlayerTable(CNetPlayerTablePacket* packet);
    b32 SendPlayerUpdate(CPlayerSlot* player);
    b32 ApplyPlayerUpdate(CNetPlayerUpdatePacket* packet);

    void RecordPlayerReady(CPlayer* unusedPlayer, unsigned long playerId);
    b32 WaitForOtherPlayers();
    b32 CheckForSessionStart(CSession* session, CPlayer* localPlayer);

    b32 GetGameSettingsFromHost();
    b32 SendGameSettings(CPlayer* recipient);
    b32 ApplyGameSettings(CNetGameSettingsPacket* config);
    b32 VerifyCustomLevel(CSession* session, CPlayer* localPlayer);
    b32 ExchangeLevelChecksums(i32 checksum);
    void SendVersionInfo(CPlayer* recipient);
    void HandleVersionCheck(CNetVersionPacket* packet);

    void ReportMaxAckLatency();
    u32 GetMaxAckLatency();
    b32 CalcGameSettings();

    void OpenLogFile(char* path);
    void CloseLogFile();
    void OpenGruntzLog();
    b32 IsLoggingEnabled();
    void WriteTag(const char*);

private:
    b32 HostSession();
    b32 JoinSession();
    b32 StartSession();
    b32 CreateMultiMgr();

public:
    CMultiMgr* m_multiMgr;
    CNetMgr* m_netMgr;
    b32 m_isHost;
    b32 m_sessionTerminated;
    b32 m_customLevelVerificationPending;
    b32 m_allPlayersReady;
    b32 m_removedByHost;
    b32 m_levelChecksumsMatch;
    b32 m_levelVerificationComplete;
    b32 m_levelChecksumReceived[PLAYER_SLOT_COUNT];
    i32 m_levelChecksums[PLAYER_SLOT_COUNT];
    b32 m_pollAbort;
    b32 m_colorSelectionRejected;
    b32 m_gameFull;
    b32 m_versionMismatch;
    b32 m_outOfSync;
    b32 m_frameSkipEnabled;
    b32 m_waitingForPlayers;
    b32 m_gameStarted;
    b32 m_waitDialogReplyReceived;
    b32 m_lobbyLaunch;
    b32 m_gameSettingsUpdated;
    b32 m_savedEffectsEnabled;
    b32 m_roundComplete;
    CString m_providerConfigPrefix;
    CString m_sessionName;
    CString m_playerName;
    i32 m_cmdDelay;
    i32 m_resendDelay;
    b32 m_gameClosed;
    b32 m_usesCustomLevel;
    CString m_builtInLevelName;
    CString m_customLevelName;
    CPlayer* m_localPlayer;
    i32 m_localPlayerId;
    i32 m_waitDialogReply;
    i32 m_unusedDialogValue;
    i32 m_processedGameFrame;
    i32 m_unusedGameFrame;
    i32 m_sendCountdownMs;
    i32 m_frameDeltaMs;
    i32 m_lastFrameTimeMs;
    u32 m_accumTime;
    i32 m_lastFrameSyncTime;
    i32 m_unusedTime1;
    i32 m_unusedTime2;
    i32 m_playerLatencyMs[PLAYER_SLOT_COUNT];
    b32 m_dynCmdDelay;

    CDWordArray m_readyPlayerIds;

    char m_unusedTail[0x660 - 0x618];
};

BOOL CALLBACK Multi_ServiceDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK Multi_JoinDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
void Multi_UpdateSelection(HWND hDlg, HWND hList);

extern i32 g_roundStartTimeMs;
extern i32 g_dropPlayerId;
extern CString g_dropPlayerName;
extern HWND g_netMessageEditHwnd;
extern b32 g_hostServicesMode;
extern b32 g_playerRosterChanged;
extern i32 g_playersInOptionsCount;
extern CFile g_gruntzLogFile;

#endif // GRUNTZ_GRUNTZ_CMULTI_H
