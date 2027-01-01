#ifndef NET_NETMGR_H
#define NET_NETMGR_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/GruntzPlayer.h>
#include <Gruntz/ObList.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/String.h>
#include <Ints.h>
#include <NetMgr/NetMsgId.h>
#include <NetMgr/NetPacketLayout.h>
#include <NetMgr/NetProviderNode.h>
#include <NetMgr/NetSlotState.h>
#include <RegMgr/RegMgr.h>
#include <RezMgr/rezmgr.h>
#include <Wap32/Object.h>

#include <basetyps.h>
#include <dplay.h>
#include <string.h>
#include <wtypes.h>

void ActiveWait(u32 milliseconds);

CString __stdcall operator+(const CString& lhs, const char* rhs);

class CPlayerSlot;
class CGruntzMgr;

class CCommandMgr;
class CNetMgr;
class CMulti;
struct GruntRec;
class CWap;

extern i32 g_dropPlayerId;

extern i32 g_localVersion;
extern i32 g_remoteVersion;

extern GUID g_dplayAppGuid;
extern i32 g_cfgWord;

struct CNetVersionPacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;

    NetMsgId m_messageId;
    i32 m_butePos;
    i32 m_cfgWord;
    // @identity-TODO: sent zero by SendVersionInfo and ignored by HandleVersionCheck;
    // the transmitted packet size and following version fields require this storage.
    char m_pad10[8];
    i32 m_remoteVersion;
    i32 m_localVersion;
};

class CPlayer;

struct CNetValuePacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    i32 m_value;
    // @identity-TODO: the value-message senders transmit this trailing word but
    // their receivers only consume m_value; no separate field meaning is proven.
    char m_padc[4];
};

struct CNetOptionsStatePacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    i32 m_value;
    // @identity-TODO: each options packet global owns a whole wire buffer; the
    // senders transmit the header only and nothing reads this part.
    char m_payload[NET_COMMAND_WIRE_BUFFER_BYTES - 3 * sizeof(i32)];
};

struct CNetPlayerRegistrationPacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    u8 m_active;
    GZ_ENUM_STORAGE(ColorTint, u8) m_color;
    u8 m_humanControlled;
    GZ_ENUM_STORAGE(BattlezDifficulty, u8) m_difficulty;
    u8 m_preferredPlayerIndex;
    u8 m_maxGruntz;
    u8 m_ready;
    i32 m_networkPlayerId;
    char m_name[0x28 - 0x14];
};

struct CNetPlayerUpdatePacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    i32 m_playerIndex;
    u8 m_active;
    GZ_ENUM_STORAGE(ColorTint, u8) m_color;
    u8 m_humanControlled;
    GZ_ENUM_STORAGE(BattlezDifficulty, u8) m_difficulty;
    // @identity-TODO: broadcast zero and skipped by ApplyPlayerUpdate. The
    // registration packet uses the corresponding byte for its preferred slot.
    char m_pad10[1];
    u8 m_maxGruntz;
    u8 m_ready;
    i32 m_networkPlayerId;
    char m_name[0x2c - 0x18];
};

struct CNetPlayerRecord {
    u8 m_active;
    GZ_ENUM_STORAGE(ColorTint, u8) m_color;
    u8 m_humanControlled;
    GZ_ENUM_STORAGE(BattlezDifficulty, u8) m_difficulty;
    // @identity-TODO: retained in the player-table wire record, between difficulty
    // and maximum grunt count; the table sender and receiver assign it no meaning.
    u8 m_pad04;
    u8 m_maxGruntz;
    u8 m_ready;
    i32 m_networkPlayerId;
    char m_name[0x20 - 0x0c];
};

struct CNetPlayerTablePacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    CNetPlayerRecord m_rows[4];
};

GZ_ENUM_CONST_BEGIN(NetAdvance)
    NET_ADVANCE_NONE = -1,
    NET_ADVANCE_COUNT = 3
GZ_ENUM_CONST_END(NetAdvance)

class CMultiPlayer {
public:
    NetSlotState m_state;
    b32 m_isDraining;

    i32 m_drainSequence;
    CPlayerSlot* m_player;

    i32 m_latency;

    i32 m_contiguousSequence;
    i32 m_peerWindowBase;

    CMulti* m_owner;

    CPtrList m_records;
    i32 m_drainAckFlags[PLAYER_SLOT_COUNT];
    i32 m_receivedAhead[NET_ADVANCE_COUNT];
    i32 m_peerReceivedAhead[NET_ADVANCE_COUNT];

    CMultiPlayer();
    ~CMultiPlayer();
    void Term();
    void RecordReceivedSequence(i32 sequence);
    void RecordPeerWindowBase(i32 sequence);
    void ClearAdvance(i32* sequences);

    b32 IsAdvance(i32* sequences, i32 sequence);
    void AddAdvance(i32* sequences, i32 sequence);
    void RemoveAdvance(i32* sequences, i32 sequence);
    void AddRecord(GruntRec* record);
    void RemoveRecord(i32 sequence);
    void GetRecordRange(i32* minimum, i32* maximum);
    GruntRec* FindRecord(i32 sequence);
    void ClearRecords();
    void Drop();
    void Reset();
    void Clear();
    void ClearCommandWindow() {
        ClearRecords();
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            m_drainAckFlags[i] = 0;
        }
        ClearAdvance(ReceivedAhead());
        ClearAdvance(PeerReceivedAhead());
    }
    CString GetName();
    b32 Init(CMulti* owner, CPlayerSlot* player, i32 state);
    b32 ProcessPacket(i32 playerId, char* packet, i32 packetSize);

    b32 DrainAcknowledged();
    inline void QueueRecord(GruntRec* record, u8 entryCount, char* cursor, i32 remaining);
    char* AdvanceToString(i32* sequences);
    CPlayerSlot* const& GetPlayer() const {
        return m_player;
    }
    b32 IsDraining() const {
        return m_isDraining;
    }
    i32* ReceivedAhead() {
        return m_receivedAhead;
    }
    i32* PeerReceivedAhead() {
        return m_peerReceivedAhead;
    }
    i32 GetContiguousSequence() const {
        return m_contiguousSequence;
    }
    b32 HasReceivedThrough(i32 sequence) const {
        return !(m_contiguousSequence < sequence);
    }
};

struct GruntRec {
    i32 m_sequence;
    i32 m_checksum;
    unsigned char m_entryCount;
    i32 m_payloadLength;
    u8 m_payload[NET_COMMAND_RECORD_PAYLOAD_BYTES];
};

class CGruntzCommand;
struct CNetPacketPrefix;
struct CNetMsg;
struct CNetGameSettingsPacket;
struct CNetChatPacket;

union CNetWireMsg {
    char* m_bytes;
    i32* m_dwords;
    CNetMsg* m_msg;
    CNetPacketPrefix* m_prefix;
    LPDPMSG_GENERIC m_system;
    LPDPMSG_CREATEPLAYERORGROUP m_playerCreated;
    LPDPMSG_DESTROYPLAYERORGROUP m_playerDestroyed;
    CNetPlayerRegistrationPacket* m_playerRegistration;
    CNetPlayerUpdatePacket* m_playerUpdate;
    CNetPlayerTablePacket* m_playerTable;
    CNetVersionPacket* m_versionCheck;
    CNetGameSettingsPacket* m_gameSettings;
    CNetChatPacket* m_chat;
};

GruntRec* AllocateGruntRecord(i32 clear);
void RecycleGruntRecord(GruntRec* cmd);

class CMultiMgr {
public:
    void SetLocalPlayer(CPlayer* player) {
        m_localPlayer = player;
    }
    i32 GetCommandTick() const {
        return m_commandTick;
    }

    CGruntzMgr* m_mgr;

    CMulti* m_owner;
    CNetMgr* m_netMgr;
    CPlayer* m_localPlayer;

    i32 m_commandTick;
    b32 m_batchBuilt;
    i32 m_sequence;
    i32 m_commandPeriod;
    CMultiPlayer m_slots[PLAYER_SLOT_COUNT];
    CGruntzCommand* m_commandByTick[0x80];
    GruntRec m_commandRecords[0x80];

    CMultiPlayer* FindSlotByPlayerId(i32 playerId);
    void KeepEveryoneAlive();
    b32 AllPeerWindowsReached(i32 sequence);
    void RecordSequenceForAllSlots(i32 sequence);
    void RecordPeerWindowForAllSlots(i32 sequence);
    b32 IsEveryoneAlive(unsigned long latencyLimit);
    CMultiPlayer* AddPlayer(i32 index, i32 state);
    b32 VerifyChecksums();
    void Clear();
    void Reset();
    b32 ReadyForSequence(i32 sequence);

    CMultiPlayer* GetDeadPlayer(unsigned long latencyThreshold);

    b32 Init(CGruntzMgr* mgr, class CMulti* owner, CNetMgr* netMgr);

    ~CMultiMgr();
    void Term();
    i32 ReceiveMessages(unsigned long elapsedMs);
    b32 Dispatch(i32 senderId, CNetPacketPrefix* message, i32 messageSize);
    b32 DispatchSystemMessage(LPDPMSG_GENERIC message, i32 messageSize);
    i32 SendMessages();
    i32 SendDropMessages();

    b32 SendDropMessage(i32 sequence, GruntRec* record, u8 flags, i32 sourceSlot, i32 recipientId);
    i32 SendNormalMessages();
    b32 SendNormalMessage(CMultiPlayer* slot, i32 sequence);
    void CheckDroppedPlayers();
    b32 AdvanceFrame();
    CGruntzCommand* GetCommandAtTick(i32 commandTick);

    void ScheduleCommand(CGruntzCommand* command, u8 tickOffset);

    i32 ComputeChecksum();

    void BuildGruntzCrcInfo();

    CMultiMgr() {
        Clear();
    }
};

class CSession;

class CSession : public CObject {
public:
    DPSESSIONDESC2 m_sessionDesc;

    __POSITION* m_listPosition;

    CSession() {
        memset(&m_sessionDesc, 0, sizeof(m_sessionDesc));
        m_listPosition = NULL;
    }
    RVA(0x001793b0, 0x46)
    virtual ~CSession() OVERRIDE {
        FreeSessionStrings();
    }
    i32 Initialize(LPCDPSESSIONDESC2 sessionDesc);

    void FreeSessionStrings();

    RVA(0x000b76a0, 0x4)
    char* GetName() {
        return m_sessionDesc.lpszSessionNameA;
    }
};

class CPlayer : public CObject {
public:
    DPID m_playerId;
    CString m_friendlyName;
    CString m_formalName;
    DWORD m_flags;
    // @identity-TODO: both slots are independently zeroed and deleted, but no
    // surviving retail writer or reader proves what either buffer contains.
    char* m_ownedBufferB;
    char* m_ownedBufferA;
    // @identity-TODO: player-node initialization zeroes this word; neither owned
    // buffer management nor list traversal reads it.
    i32 m_reserved1c;
    __POSITION* m_listPosition;

    CPlayer() {
        m_playerId = 0;
        m_listPosition = NULL;
        m_ownedBufferA = NULL;
        m_ownedBufferB = NULL;
    }
    RVA(0x00179420, 0x8a)
    virtual ~CPlayer() OVERRIDE {
        m_playerId = 0;
        m_listPosition = NULL;
        if (m_ownedBufferA) {
            delete[] m_ownedBufferA;
        }
        m_ownedBufferA = NULL;
        if (m_ownedBufferB) {
            delete[] m_ownedBufferB;
        }
        m_ownedBufferB = NULL;
    }

    i32 Initialize(DPID playerId, const char* shortName, const char* longName, DWORD flags);

    const DPID& GetPlayerId() const {
        return m_playerId;
    }

    RVA(0x000ba170, 0x20)
    CString GetFriendlyName() {
        return m_friendlyName;
    }
};

extern BOOL __stdcall NetEnumSessionCallback(
    LPCDPSESSIONDESC2 sessionDesc,
    LPDWORD timeoutMs,
    DWORD flags,
    LPVOID context
);

extern BOOL __stdcall
NetEnumPlayerCallback(DPID playerId, DWORD playerType, LPCDPNAME name, DWORD flags, LPVOID context);

struct CNetPacketPrefix {
    u8 m_routeFlags;
    u8 m_routeSlot;
};

class CChatMgr;

struct CNetChatPacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    i32 m_value;
    char m_text[NET_COMMAND_WIRE_BUFFER_BYTES - 3 * sizeof(i32)];
};

extern b32 g_playerRosterChanged;
extern i32 g_playersInOptionsCount;

struct CNetProviderNode;

// Retail value of __FILE__ in this header.
#define NETMGR_H_FILE "c:\\proj\\incs\\netmgr.h"

class CNetMgr : public CObject {
public:
    virtual ~CNetMgr() OVERRIDE;

    CPlayer* FindPlayerById(DPID playerId);
    struct CNetProviderNode* FindProvider(i32 providerKind);

    i32 RemovePlayer(CPlayer* player);
    i32 RemovePlayerById(DPID playerId);
    i32 RemoveSessionListing(CSession* node);
    i32 GetMaxPlayers();
    i32 GetConnectionLatency(DWORD flags);
    CPlayer* GetPlayerNodeData(DPID playerId);
    i32 Send(CPlayer* sender, CPlayer* recipient, DWORD flags, void* message, DWORD messageSize);

    i32 SendEx(
        DPID senderId,
        DPID recipientId,
        DWORD flags,
        LPVOID message,
        DWORD messageSize,
        DWORD priority,
        DWORD timeoutMs,
        LPVOID context,
        LPDWORD messageId
    );
    i32 SendById(DPID senderId, DPID recipientId, DWORD flags, void* message, DWORD messageSize);
    i32
    Receive(CPlayer* sender, CPlayer* recipient, DWORD flags, void* message, LPDWORD messageSize);
    i32 BroadcastFrom(CPlayer* sender, DWORD flags, void* message, DWORD messageSize);
    i32 GetPlayerCaps(CPlayer* player, LPDPCAPS caps, DWORD flags);
    i32 GetCaps(LPDPCAPS caps, DWORD flags);

    void Destroy();
    void ClearProviders();
    void ClearSessionListings();
    void ClearPlayers();

    i32 ReadProviderSelection(HWND hList);
    i32 ReadSessionSelection(HWND hList);

    CSession* GetSelectedSession() const {
        return m_selectedSession;
    }
    void SetSelectedSession(CSession* session) {
        m_selectedSession = session;
    }

    i32 EnumerateSessions(DWORD timeoutMs, DWORD flags);

    i32 Initialize(void* lobby, GUID appGuid);

    CSession* AddSessionListing(LPCDPSESSIONDESC2 sessionDesc);
    void PopulateSessionList(HWND hList);
    CPlayer* JoinSessionAndCreatePlayer(
        CSession* session,
        const char* shortName,
        const char* longName,
        HANDLE eventHandle
    );
    i32 EnumerateAllPlayers();
    i32 EnumerateSessionPlayers(CSession* session, DWORD flags);
    CPlayer* AddPlayer(DPID playerId, const char* shortName, const char* longName, DWORD flags);

    CPlayer* CreatePlayer(const char* shortName, const char* longName, HANDLE eventHandle);
    void PopulatePlayerList(HWND hList);

    i32 InitializeFromProvider(CNetProviderNode* provider, GUID appGuid);
    i32 EnumServiceProviders(b32 validateProviders);
    CNetProviderNode* AddProvider(GUID* providerGuid, const char* providerName);
    CSession*
    CreateSession(i32 maxPlayers, char* sessionName, i32 applicationData, const char* password);

    static void ReportError(const char* file, i32 line, HRESULT hr, HWND hWnd);

    static void SetReportMode(b32 log, b32 msgBox, b32 beep, b32 debugOutput);
    void PopulateProviderList(HWND hList, i32 excludedProviderKinds);

    GUID m_appGuid;
    LPDIRECTPLAY m_directPlayBase;
    IDirectPlay4A* m_directPlay;

    CObList m_providers;
    CObList m_sessionListings;
    CObList m_players;

    CNetProviderNode* m_selectedProvider;

    CSession* m_selectedSession;
    CPlayer* m_selectedPlayer;
    POSITION m_providerCursor;
    POSITION m_sessionCursor;
    POSITION m_playerCursor;
    // @identity-TODO: unaccessed tail retained for the CNetMgr allocation in CMulti.
    i32 m_reserved88;

    CNetProviderNode* GetFirstProvider() {
        m_providerCursor = m_providers.GetHeadPosition();
        return m_providerCursor != NULL
                   ? static_cast<CNetProviderNode*>(m_providers.GetNext(m_providerCursor))
                   : NULL;
    }
    CNetProviderNode* GetNextProvider() {
        if (m_providerCursor != NULL) {
            CNetProviderNode* next =
                static_cast<CNetProviderNode*>(m_providers.GetAt(m_providerCursor));
            m_providers.GetNext(m_providerCursor);
            return next;
        }
        return NULL;
    }
    CSession* GetFirstSession() {
        m_sessionCursor = m_sessionListings.GetHeadPosition();
        return m_sessionCursor != NULL
                   ? static_cast<CSession*>(m_sessionListings.GetNext(m_sessionCursor))
                   : NULL;
    }
    CSession* GetNextSession() {
        if (m_sessionCursor != NULL) {
            CSession* next = static_cast<CSession*>(m_sessionListings.GetAt(m_sessionCursor));
            m_sessionListings.GetNext(m_sessionCursor);
            return next;
        }
        return NULL;
    }
    CPlayer* GetFirstPlayer() {
        m_playerCursor = m_players.GetHeadPosition();
        return m_playerCursor != NULL ? static_cast<CPlayer*>(m_players.GetNext(m_playerCursor))
                                      : NULL;
    }
    CPlayer* GetNextPlayer() {
        if (m_playerCursor != NULL) {
            CPlayer* next = static_cast<CPlayer*>(m_players.GetAt(m_playerCursor));
            m_players.GetNext(m_playerCursor);
            return next;
        }
        return NULL;
    }

    i32 GetMessageCount(CPlayer* player) {
        if (player == NULL) {
            return 0;
        }
        DWORD messageCount;
        i32 hr = m_directPlay->GetMessageCount(player->GetPlayerId(), &messageCount);
        return hr ? 0 : messageCount;
    }
    i32 ReceiveMessage(DPID* sender, CPlayer* recipient, void* message, LPDWORD messageSize) {
        DPID recipientId = recipient->GetPlayerId();
        i32 hr = m_directPlay->Receive(sender, &recipientId, DPRECEIVE_ALL, message, messageSize);
        if (hr) {
            ReportError(NETMGR_H_FILE, 321, hr, NULL);
        }
        return hr;
    }

    CNetMgr() {
        m_directPlayBase = NULL;
        m_directPlay = NULL;
    }
};

static BOOL __stdcall NetEnumProviderCallback(
    LPGUID providerGuid,
    LPSTR providerName,
    DWORD majorVersion,
    DWORD minorVersion,
    LPVOID context
);

#endif // NET_NETMGR_H
