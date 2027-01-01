#ifndef GRUNTZ_GRUNTZ_CMULTI_H
#define GRUNTZ_GRUNTZ_CMULTI_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/BattlezDifficulty.h>
#include <Gruntz/GameStateId.h>
#include <Gruntz/GlyphStringDraw.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/Play.h>
#include <NetMgr/NetMsgId.h>

#include <dplay.h>

class CGameApp;
class CTriggerMgr;
class CMidiMgr;
class CChatMgr;
class CGruntzChatBox;
class CAmbientSoundMgr;
class CNetMgr;
class CNetPlayerNode;
struct CNetValuePacket;
struct CNetVersionPacket;
struct CNetPlayerRegistrationPacket;
struct CNetPlayerUpdatePacket;
struct CNetPlayerTablePacket;
struct CNetGameConfigPacket;
class CPlayerSlot;
class CMultiMgr;

void FillSessionList(HWND hList, CNetMgr* manager);
BOOL CALLBACK Multi_JoinDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

BOOL CALLBACK Multi_ServiceDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

class CNetSessionListNode;

struct CNetProviderNode;

class CMulti;

class CMulti : public CPlay {
public:
    CMulti() {
        m_session = NULL;
        m_netMgr = NULL;
        m_savedEffectsEnabled = true;
        m_usesCustomLevel = false;
        m_autoCommandDelay = true;
    }
    virtual ~CMulti() OVERRIDE;

    virtual i32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;

    virtual void Term() OVERRIDE;
    virtual i32 GetType() OVERRIDE;

    virtual i32 OnUpdate() OVERRIDE;
    virtual i32 OnEnter(i32 previousState) OVERRIDE;
    virtual i32 OnExit(i32 nextState) OVERRIDE;
    virtual i32 OnChar(i32 charCode, long keyData) OVERRIDE;
    virtual i32 OnNextLevel() OVERRIDE;
    virtual i32 UnusedPlayQuery() OVERRIDE;
    virtual i32 GetGameFrameNumber() OVERRIDE;

    virtual i32 SetLevel(i32 level, i32 unused) OVERRIDE;

    virtual void UnloadLevel() OVERRIDE;
    virtual void UpdateGameplayInput() OVERRIDE;

    CGruntzMgr* Mgr() {
        return m_mgr;
    }

    CNetMgr* Network() {
        return m_netMgr;
    }

    void AppendEditLine(HWND edit, const char* str);

    CNetPlayerNode* LocalPlayer() {
        return m_localPlayer;
    }

    CGruntzMgr* NetGameMgr() {
        return m_mgr;
    }

    i32& SelectedLevelIndex() {
        return m_levelIndex;
    }

    CMultiMgr* Session() {
        return m_session;
    }

    CString GetSessionName();
    RVA(0x000b7ad0, 0x23)
    CString GetPlayerName() {
        return m_playerName;
    }

    RVA(0x000b6090, 0x23)
    CString GetLevelName() {
        return m_builtInLevelName;
    }
    RVA(0x000b60d0, 0x23)
    CString GetCustomLevelName() {
        return m_customLevelName;
    }
    i32 GetCmdDelay();
    i32 GetResendDelay();
    void ShowNetworkMessage(const char* message, i32 code);

    void ShowNetworkMessageById(u32 stringId, i32 code);
    void ReportNetError(i32 code);

private:
    i32 JoinSession();

public:
    i32 RunErrorDialog(char* tmpl, DLGPROC handler, i32 lparam);
    void SendKeepAliveMessage();

    i32 LoadAndSynchronizeLevel(i32 level);
    i32 SetupLobbyConnection();
    void DoDropPlayer();

    i32 CreateHostPlayer(
        void* hostToken,
        const char* name,
        ColorTint color,
        i32 cmdDelay,
        i32 resend,
        i32 unused6,
        i32 unused7,
        i32 unused8
    );

    void BroadcastPlayerIdMessage(NetMsgId code, i32 flag);

    void BroadcastValueMessage(NetMsgId id, u32 value, i32 flag);

    i32 DropLobbyPlayer(i32 slotIndex);
    i32 ExchangeLevelChecksums(i32 checksum);
    i32 ResolveLocalPlayer();
    void ReportMaxAckLatency();
    i32 VerifyCustomLevel(CNetSessionListNode* session, CNetPlayerNode* localPlayer);
    i32 PollSession();
    i32 AutoTuneCmdDelay();

    void DoDropPlayerDialog();

    i32 BroadcastPlayerTable(CNetPlayerNode* recipient);
    i32 BroadcastPlayerUpdate(CPlayerSlot* player);

    i32 RegisterLocalPlayer(
        const char* name,
        ColorTint color,
        i32 preferredPlayerIndex,
        i32 networkPlayerId
    );

    i32 SendChatMessage(char* text, i32 prefixPlayerName, i32 echoLocally, HWND edit);
    i32 ReadGroupSel();
    i32 AdvanceGameFrame();
    void DrawGameFrame();
    void DoOutOfSyncDialog();

    i32 SetupNetworkConnection();
    void Close();
    CNetProviderNode* SelectNetworkProvider();
    i32 DetectConnectionConfig();
    void ApplyCmdDelayDefaults();

    i32 ShowMultiStartDlg();
    CNetSessionListNode* CreateHostSessionAndPlayer();
    i32 OnJoinConfirm(HWND hDlg);

    i32 PollSessionGated(i32 sessionGate, i32 pollGate);
    i32 BroadcastValuePacket(CNetValuePacket* packet, i32 flags);
    i32 BroadcastPacket(void* packet, i32 packetSize, i32 flags);
    i32 SendValuePacketTo(CNetPlayerNode* recipient, CNetValuePacket* packet, i32 flags);
    i32 SendPlayerIdMessageTo(CNetPlayerNode* recipient, NetMsgId messageId, i32 flags);
    i32 SendToPlayer(i32 recipientId, unsigned long messageId, unsigned long flags);
    i32 SendValueMessageTo(CNetPlayerNode* recipient, i32 messageId, u32 value, i32 flags);
    i32 SendPacketTo(CNetPlayerNode* recipient, void* packet, i32 packetSize, i32 flags);
    i32 SendValueMessageToId(i32 recipientId, NetMsgId messageId, i32 value, i32 flags);
    i32 ProcessMessage(unsigned long senderId, void* packet, unsigned long packetSize);
    i32 HandleSystemMessage(LPDPMSG_GENERIC message, i32 unusedMessageSize);
    i32 OnPlayerLeft(i32 playerId);
    void ApplyPlayerDrop(i32 playerId);
    void WriteTag(const char*);

    void RecordPlayerReady(CNetPlayerNode* unusedPlayer, i32 playerId);
    i32 WaitForOtherPlayers();
    i32 HandlePlayerCreated(LPDPMSG_CREATEPLAYERORGROUP message);
    i32 ApplyPlayerTable(CNetPlayerTablePacket* packet);
    i32 RegisterPlayer(
        const char* name,
        ColorTint color,
        b32 humanControlled,
        BattlezDifficulty difficulty,
        i32 preferredPlayerIndex,
        i32 networkPlayerId
    );
    i32 RegisterPlayerFromPacket(CNetPlayerRegistrationPacket* packet);
    i32 DeactivatePlayer(i32 slotIndex);
    i32 RequestMultiplayerPause();
    void DoPauseDialog();
    void ShowMultiplayerOptionsDialog();
    i32 ApplyPlayerUpdate(CNetPlayerUpdatePacket* packet);
    i32 SendPause();
    i32 AnnounceOptionsClosed();
    i32 CreateSession();
    u32 FrameSyncWait();
    i32 SetupTcpIpConfig();
    i32 CreateLocalPlayer();
    i32 WaitForGameConfig();
    i32 SendGameConfig(CNetPlayerNode* recipient);
    i32 ApplyGameConfig(CNetGameConfigPacket* config);
    i32 ResetPlayerCommands(i32 playerId);
    u32 GetMaxAckLatency();
    void HandleVersionCheck(CNetVersionPacket* packet);
    void SendVersionCheck(CNetPlayerNode* recipient);

    void SetSessionName(CString s);
    void SetPlayerName(CString s);

    CMultiMgr* m_session;
    CNetMgr* m_netMgr;
    b32 m_isHost;
    b32 m_sessionTerminated;
    b32 m_customLevelVerificationPending;
    b32 m_allPlayersReady;
    b32 m_removedByHost;
    b32 m_levelChecksumsMatch;
    b32 m_levelVerificationComplete;
    i32 m_levelChecksumReceived[4];
    i32 m_levelChecksums[4];
    b32 m_pollAbort;
    b32 m_colorSelectionRejected;
    b32 m_gameFull;
    b32 m_versionMismatch;
    b32 m_outOfSync;
    b32 m_syncGate;
    b32 m_waitingForPlayers;
    b32 m_gameStarted;
    b32 m_waitDialogReplyReceived;
    b32 m_lobbyLaunch;
    b32 m_gameConfigUpdated;
    b32 m_savedEffectsEnabled;
    b32 m_roundComplete;
    CString m_providerConfigPrefix;
    CString m_gameName;
    CString m_playerName;
    i32 m_commandDelay;
    i32 m_resendInterval;
    b32 m_gameClosed;
    b32 m_usesCustomLevel;
    CString m_builtInLevelName;
    CString m_customLevelName;
    CNetPlayerNode* m_localPlayer;
    i32 m_localPlayerId;
    i32 m_lastSenderId;
    // @identity-TODO: unaccessed word required by m_processedCommandTick's retail offset.
    char m_p5c4[0x5cc - 0x5c8];
    i32 m_processedCommandTick;
    // @identity-TODO: session reset only zeroes this word.
    i32 m_reserved5d0;
    i32 m_sendCountdownMs;
    i32 m_frameDeltaMs;
    i32 m_lastFrameTimeMs;
    u32 m_accumTime;
    i32 m_lastFrameSyncTime;
    // @identity-TODO: state entry and session reset zero both words; timing code
    // does not read them, so their original roles remain unknown.
    i32 m_reserved5e8;
    i32 m_reserved5ec;
    i32 m_playerLatencyMs[4];
    b32 m_autoCommandDelay;

    CDWordArray m_readyPlayerIds;

    // @identity-TODO: unaccessed tail retained for TransitionState's CMulti allocation.
    char m_pad618[0x660 - 0x618];
};

extern CMulti* g_multiState;
extern CString g_sessionName;
extern i32 g_battlezTurnPlayerIndex;

extern CNetMgr* g_netMgr;

extern b32 g_hostServicesMode;

extern HWND g_sessionListHwnd;

void MultiJoinHandler();

class CFile;

extern i32 g_serviceId;

extern CMulti* g_connectRptMgr;
void Multi_UpdateSelection(HWND hDlg, HWND hList);

extern HWND g_netMessageEditHwnd;

extern char g_gameKey[];
extern u32 g_ackThrottleDeadline;

#endif // GRUNTZ_GRUNTZ_CMULTI_H
