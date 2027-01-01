#ifndef NET_NETMGR_H
#define NET_NETMGR_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>

#include <dplay.h>
#include <string.h>

// What CNetMgr::FindProvider looks for.
GZ_ENUM_CONST_BEGIN(NetProviderFindKind)
    NETPROVIDER_FIND_TCPIP = 1,
    NETPROVIDER_FIND_IPX = 2,
    NETPROVIDER_FIND_ENGAGE = 5
GZ_ENUM_CONST_END(NetProviderFindKind)

// What CNetMgr::PopulateProviderList leaves out of the list.
GZ_ENUM_CONST_BEGIN(NetProviderExcludeFlags)
    NETPROVIDER_EXCLUDE_TCPIP = 0x1,
    NETPROVIDER_EXCLUDE_IPX = 0x2
GZ_ENUM_CONST_END(NetProviderExcludeFlags)

struct CNetProviderNode : public CObject {
    GUID* m_providerGuid;
    CString m_providerName;
    POSITION m_listPosition;

    CNetProviderNode() {
        m_providerGuid = NULL;
        m_listPosition = NULL;
    }
    RVA(0x00179340, 0x48)
    virtual ~CNetProviderNode() OVERRIDE {
        m_providerGuid = NULL;
        m_listPosition = NULL;
    }
    RVA(0x00179300, 0x20)
    CString ProviderName() {
        return m_providerName;
    }

    b32 IsIpxProvider();
    b32 IsTcpIpProvider();
    b32 IsModemProvider();
    b32 IsSerialProvider();
    b32 IsEngageProvider();
};

class CSession : public CObject {
public:
    DPSESSIONDESC2 m_sessionDesc;
    POSITION m_listPosition;

    CSession() {
        memset(&m_sessionDesc, 0, sizeof(m_sessionDesc));
        m_listPosition = NULL;
    }
    RVA(0x001793b0, 0x46)
    virtual ~CSession() OVERRIDE {
        FreeSessionStrings();
    }

    b32 Initialize(LPCDPSESSIONDESC2 sessionDesc);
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
    POSITION m_listPosition;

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

    b32 Initialize(DPID playerId, const char* shortName, const char* longName, DWORD flags);

    const DPID& GetPlayerId() const {
        return m_playerId;
    }

    RVA(0x000ba170, 0x20)
    CString GetFriendlyName() {
        return m_friendlyName;
    }
};

// Retail value of __FILE__ in this header.
#define NETMGR_H_FILE "c:\\proj\\incs\\netmgr.h"

class CNetMgr : public CObject {
public:
    CNetMgr() {
        m_directPlayBase = NULL;
        m_directPlay = NULL;
    }
    virtual ~CNetMgr() OVERRIDE;

    b32 InitializeFromProvider(CNetProviderNode* provider, GUID appGuid);
    b32 Initialize(void* lobby, GUID appGuid);
    void Destroy();

    HRESULT EnumServiceProviders(b32 listAll);
    CNetProviderNode* AddProvider(GUID* providerGuid, const char* providerName);
    void ClearProviders();
    void PopulateProviderList(HWND hList, i32 excludedProviderKinds);
    CNetProviderNode* ReadProviderSelection(HWND hList);
    CNetProviderNode* FindProvider(i32 providerKind);

    HRESULT EnumerateSessions(DWORD timeoutMs, DWORD flags);
    CSession* AddSessionListing(LPCDPSESSIONDESC2 sessionDesc);
    void ClearSessionListings();
    void PopulateSessionList(HWND hList);
    CSession* ReadSessionSelection(HWND hList);
    CSession*
    CreateSession(i32 maxPlayers, char* sessionName, i32 applicationData, const char* password);
    CPlayer* JoinSessionAndCreatePlayer(
        CSession* session,
        const char* shortName,
        const char* longName,
        HANDLE eventHandle
    );
    b32 RemoveSessionListing(CSession* node);

    HRESULT EnumerateAllPlayers();
    HRESULT EnumerateSessionPlayers(CSession* session, DWORD flags);
    CPlayer* AddPlayer(DPID playerId, const char* shortName, const char* longName, DWORD flags);
    void ClearPlayers();
    CPlayer* CreatePlayer(const char* shortName, const char* longName, HANDLE eventHandle);
    void PopulatePlayerList(HWND hList);
    b32 RemovePlayer(CPlayer* player);
    b32 RemovePlayerById(DPID playerId);
    CPlayer* FindPlayerById(DPID playerId);
    CPlayer* GetPlayerNodeData(DPID playerId);

    HRESULT
    Send(CPlayer* sender, CPlayer* recipient, DWORD flags, void* message, DWORD messageSize);
    HRESULT SendEx(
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
    HRESULT
    SendById(DPID senderId, DPID recipientId, DWORD flags, void* message, DWORD messageSize);
    HRESULT
    Receive(CPlayer* sender, CPlayer* recipient, DWORD flags, void* message, LPDWORD messageSize);
    HRESULT BroadcastFrom(CPlayer* sender, DWORD flags, void* message, DWORD messageSize);

    b32 GetCaps(LPDPCAPS caps, DWORD flags);
    b32 GetPlayerCaps(CPlayer* player, LPDPCAPS caps, DWORD flags);
    i32 GetMaxPlayers();
    i32 GetConnectionLatency(DWORD flags);

    static void ReportError(const char* file, i32 line, HRESULT hr, HWND hWnd);
    static void SetReportMode(b32 log, b32 msgBox, b32 beep, b32 trace);

    CSession* GetSelectedSession() const {
        return m_selectedSession;
    }
    void SetSelectedSession(CSession* session) {
        m_selectedSession = session;
    }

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
        HRESULT hr = m_directPlay->GetMessageCount(player->GetPlayerId(), &messageCount);
        return hr != DP_OK ? 0 : messageCount;
    }
    HRESULT ReceiveMessage(DPID* sender, CPlayer* recipient, void* message, LPDWORD messageSize) {
        DPID recipientId = recipient->GetPlayerId();
        HRESULT hr =
            m_directPlay->Receive(sender, &recipientId, DPRECEIVE_ALL, message, messageSize);
        if (hr != DP_OK) {
            ReportError(NETMGR_H_FILE, 321, hr, NULL);
        }
        return hr;
    }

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
};

#endif // NET_NETMGR_H
