// The library's DirectPlay GUIDs are defined by this file: <dplay.h> then
// <dplobby.h> under INITGUID, ahead of the first include of <objbase.h>.
// IDIRECTPLAY2_OR_GREATER keeps IID_IDirectPlay out of them, as in retail.
#define INITGUID
#define IDIRECTPLAY2_OR_GREATER

#include <StdAfx.h>

#include <rva.h>

#include <NetMgr/NetMgr.h>

#include <ComOutRef.h>
#include <NetMgr/NetGuids.h>
#include <NetMgr/NetProviderFindKind.h>
#include <NetMgr/NetProviderNode.h>
#include <SafeDelete.h>

#include <dplay.h>
#include <dplobby.h>
#include <objbase.h>
#include <string.h>
#include <windowsx.h>

// Retail value of __FILE__ here; the line arguments are its __LINE__ values.
#define NETMGR_FILE "C:\\Proj\\NetMgr\\NetMgr.cpp"

DATA(0x002bf840)
// Set by EnumServiceProviders for the callback, which gets only the manager.
static b32 s_listAllProviders = false;

DATA(0x00224d58)
GUID g_directPlayIpxProviderGuid =
    {0x685bc400, 0x9d2c, 0x11cf, {0xa9, 0xcd, 0x00, 0xaa, 0x00, 0x68, 0x86, 0xe3}};
DATA(0x00224d68)
GUID g_directPlayTcpIpProviderGuid =
    {0x36e95ee0, 0x8577, 0x11cf, {0x96, 0x0c, 0x00, 0x80, 0xc7, 0x53, 0x4e, 0x82}};
DATA(0x00224d78)
GUID g_directPlayModemProviderGuid =
    {0x44eaa760, 0xcb68, 0x11cf, {0x9c, 0x4e, 0x00, 0xa0, 0xc9, 0x05, 0x42, 0x5e}};
DATA(0x00224d88)
GUID g_directPlaySerialProviderGuid =
    {0x0f1d6860, 0x88d9, 0x11cf, {0x9c, 0x4e, 0x00, 0xa0, 0xc9, 0x05, 0x42, 0x5e}};
DATA(0x00224d98)
GUID g_directPlayEngageProviderGuid =
    {0xd223b400, 0x0a7d, 0x11d1, {0x90, 0xc3, 0x00, 0x60, 0x97, 0x72, 0x58, 0x40}};

RVA(0x001780b0, 0xbb)
b32 CNetMgr::InitializeFromProvider(CNetProviderNode* provider, GUID appGuid) {
    GUID* guid = provider->m_providerGuid;
    if (guid == NULL) {
        return false;
    }
    HRESULT hr = DirectPlayCreate(guid, &m_directPlayBase, NULL);
    if (hr != DP_OK || m_directPlayBase == NULL) {
        ReportError(NETMGR_FILE, 65, hr, NULL);
        return false;
    }

    hr = m_directPlayBase->QueryInterface(IID_IDirectPlay4A, PtrOut(&m_directPlay));
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 80, hr, NULL);
        Destroy();
        return false;
    }

    m_providerCursor = NULL;
    m_sessionCursor = NULL;
    m_playerCursor = NULL;

    m_appGuid = appGuid;
    m_selectedProvider = provider;
    m_selectedSession = NULL;
    m_selectedPlayer = NULL;
    return true;
}

RVA(0x00178170, 0xba)
b32 CNetMgr::Initialize(void* lobbyIface, GUID appGuid) {
    IDirectPlayLobby* lobby = static_cast<IDirectPlayLobby*>(lobbyIface);

    IDirectPlay2* opened = NULL;
    HRESULT hr = lobby->Connect(0, &opened, NULL);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 120, hr, NULL);
        Destroy();
        return false;
    }
    hr = opened->QueryInterface(IID_IDirectPlay4A, PtrOut(&m_directPlay));
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 129, hr, NULL);
        Destroy();
        return false;
    }

    m_providerCursor = NULL;
    m_sessionCursor = NULL;
    m_playerCursor = NULL;
    m_appGuid = appGuid;
    m_selectedProvider = NULL;
    m_selectedSession = NULL;
    m_selectedPlayer = NULL;
    return true;
}

RVA(0x00178230, 0x49)
void CNetMgr::Destroy() {
    ClearProviders();
    ClearSessionListings();
    ClearPlayers();

    SAFE_RELEASE(m_directPlayBase);

    if (m_directPlay != NULL) {
        m_directPlay->Close();
        m_directPlay->Release();
        m_directPlay = NULL;
    }
}

RVA(0x00178280, 0x43)
i32 CNetMgr::EnumServiceProviders(b32 listAll) {
    ClearProviders();

    s_listAllProviders = listAll;
    HRESULT hr = DirectPlayEnumerate(&NetEnumProviderCallback, this);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 218, hr, NULL);
        return hr;
    }
    return DP_OK;
}

RVA(0x001782d0, 0x86)
static BOOL __stdcall NetEnumProviderCallback(
    LPGUID providerGuid,
    LPSTR providerName,
    DWORD majorVersion,
    DWORD minorVersion,
    LPVOID context
) {
    CNetMgr* manager = static_cast<CNetMgr*>(context);
    if (manager == NULL) {
        return FALSE;
    }

    if (!s_listAllProviders) {
        LPDIRECTPLAY dp = NULL;
        HRESULT hr = DirectPlayCreate(providerGuid, &dp, NULL);
        if (hr != DP_OK) {
            CNetMgr::ReportError(NETMGR_FILE, 254, hr, NULL);
            return TRUE;
        }
        if (dp == NULL) {
            return TRUE;
        }
        dp->Release();
    }

    return manager->AddProvider(providerGuid, providerName) != NULL;
}

RVA(0x00178360, 0xc8)
CNetProviderNode* CNetMgr::AddProvider(GUID* providerGuid, const char* providerName) {
    CNetProviderNode* node = new CNetProviderNode();

    if (providerGuid == NULL || providerName == NULL) {
        delete node;
        return NULL;
    }

    node->m_providerGuid = providerGuid;
    node->m_providerName = providerName;
    node->m_listPosition = m_providers.AddTail(node);
    return node;
}

RVA(0x00178430, 0x3a)
void CNetMgr::ClearProviders() {
    POSITION pos = m_providers.GetHeadPosition();
    while (pos != NULL) {
        delete static_cast<CNetProviderNode*>(m_providers.GetNext(pos));
    }
    m_providers.RemoveAll();
    m_providerCursor = NULL;
    m_selectedProvider = NULL;
}

RVA(0x00178470, 0x11e)
void CNetMgr::PopulateProviderList(HWND hList, i32 excludedProviderKinds) {
    if (hList == NULL) {
        return;
    }

    ListBox_ResetContent(hList);

    CNetProviderNode* provider = GetFirstProvider();
    while (provider != NULL) {
        if ((excludedProviderKinds & NETPROVIDER_EXCLUDE_TCPIP) && provider->IsTcpIpProvider()) {
            provider = GetNextProvider();
            continue;
        }
        if ((excludedProviderKinds & NETPROVIDER_EXCLUDE_IPX) && provider->IsIpxProvider()) {
            provider = GetNextProvider();
            continue;
        }
        i32 itemIndex = ListBox_AddString(hList, provider->ProviderName());
        if (itemIndex != LB_ERR) {
            ListBox_SetItemData(hList, itemIndex, provider);
        }
        provider = GetNextProvider();
    }
}

RVA(0x00178590, 0x78)
i32 CNetMgr::ReadProviderSelection(HWND hList) {
    if (hList == NULL) {
        return 0;
    }
    i32 selection = ListBox_GetCurSel(hList);
    if (selection == LB_ERR) {
        return 0;
    }
    if (selection < 0) {
        return 0;
    }
    if (selection >= m_providers.GetCount()) {
        return 0;
    }
    i32 itemData = static_cast<i32>(ListBox_GetItemData(hList, selection));
    if (itemData == LB_ERR) {
        return 0;
    }
    if (itemData == 0) {
        return 0;
    }

    // API-forced: the list box keeps the node pointer as its item data.
    m_selectedProvider = reinterpret_cast<CNetProviderNode*>(itemData);
    return itemData;
}

RVA(0x00178610, 0x8c)
i32 CNetMgr::EnumerateSessions(DWORD timeoutMs, DWORD flags) {
    ClearSessionListings();

    DPSESSIONDESC2 desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.guidApplication = m_appGuid;

    HRESULT hr = m_directPlay->EnumSessions(&desc, timeoutMs, &NetEnumSessionCallback, this, flags);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 457, hr, NULL);
        return hr;
    }
    return DP_OK;
}

RVA(0x001786a0, 0x2a)
BOOL __stdcall NetEnumSessionCallback(
    LPCDPSESSIONDESC2 sessionDesc,
    LPDWORD timeoutMs,
    DWORD flags,
    LPVOID context
) {
    CNetMgr* manager = static_cast<CNetMgr*>(context);
    if (manager != NULL && (flags & DPESC_TIMEDOUT) == 0 && sessionDesc != NULL) {
        manager->AddSessionListing(sessionDesc);
        return TRUE;
    }
    return FALSE;
}

RVA(0x001786d0, 0x77)
CSession* CNetMgr::AddSessionListing(LPCDPSESSIONDESC2 sessionDesc) {
    if (sessionDesc == NULL) {
        return NULL;
    }

    CSession* node = new CSession();

    if (!node->Initialize(sessionDesc)) {
        delete node;
        return NULL;
    }

    POSITION pos = m_sessionListings.AddTail(node);
    node->m_listPosition = pos;
    return node;
}

RVA(0x00178750, 0x3d)
void CNetMgr::ClearSessionListings() {
    POSITION pos = m_sessionListings.GetHeadPosition();
    while (pos != NULL) {
        delete static_cast<CSession*>(m_sessionListings.GetNext(pos));
    }
    m_sessionListings.RemoveAll();
    m_sessionCursor = NULL;
    m_selectedSession = NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00178790, 0x89)
void CNetMgr::PopulateSessionList(HWND hList) {
    if (hList == NULL) {
        return;
    }

    ListBox_ResetContent(hList);

    CSession* listing = GetFirstSession();

    while (listing != NULL) {
        i32 itemIndex = ListBox_AddString(hList, listing->m_sessionDesc.lpszSessionNameA);
        if (itemIndex != LB_ERR) {
            ListBox_SetItemData(hList, itemIndex, listing);
        }

        listing = GetNextSession();
    }
}

RVA(0x00178820, 0x78)
i32 CNetMgr::ReadSessionSelection(HWND hList) {
    if (hList == NULL) {
        return 0;
    }
    i32 selection = ListBox_GetCurSel(hList);
    if (selection == LB_ERR) {
        return 0;
    }
    if (selection < 0) {
        return 0;
    }
    if (selection >= m_sessionListings.GetCount()) {
        return 0;
    }
    i32 itemData = static_cast<i32>(ListBox_GetItemData(hList, selection));
    if (itemData == LB_ERR) {
        return 0;
    }
    if (itemData == 0) {
        return 0;
    }

    // API-forced: the list box keeps the node pointer as its item data.
    m_selectedSession = reinterpret_cast<CSession*>(itemData);
    return itemData;
}

RVA(0x001788a0, 0x13c)
CSession* CNetMgr::CreateSession(
    i32 maxPlayers,
    char* sessionName,
    i32 applicationData,
    const char* password
) {
    DPSESSIONDESC2 desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DPSESSION_MIGRATEHOST | DPSESSION_KEEPALIVE | DPSESSION_OPTIMIZELATENCY
                   | DPSESSION_DIRECTPLAYPROTOCOL;
    desc.guidApplication = m_appGuid;
    desc.dwMaxPlayers = maxPlayers;
    desc.lpszSessionNameA = sessionName;
    desc.dwUser1 = applicationData;
    if (password != NULL && *password != 0) {
        desc.lpszPasswordA = const_cast<char*>(password);
    }

    HRESULT hr = m_directPlay->Open(&desc, DPOPEN_CREATE);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 670, hr, NULL);
        return NULL;
    }

    DWORD descriptionSize = 0;
    m_directPlay->GetSessionDesc(NULL, &descriptionSize);
    if (descriptionSize == 0) {
        return NULL;
    }
    u8* descriptionBytes = new u8[descriptionSize];
    if (descriptionBytes == NULL) {
        return NULL;
    }
    hr = m_directPlay->GetSessionDesc(descriptionBytes, &descriptionSize);
    if (hr != DP_OK) {
        delete[] descriptionBytes;
        ReportError(NETMGR_FILE, 689, hr, NULL);
        return NULL;
    }
    // byte-forced: the session description is variable length - the record and
    // then the strings it points into - so bytes are the allocation unit.
    CSession* listing = AddSessionListing(reinterpret_cast<LPDPSESSIONDESC2>(descriptionBytes));
    delete[] descriptionBytes;
    return listing;
}

RVA(0x001789e0, 0x59)
CPlayer* CNetMgr::JoinSessionAndCreatePlayer(
    CSession* session,
    const char* shortName,
    const char* longName,
    HANDLE eventHandle
) {
    if (session == NULL) {
        return NULL;
    }

    HRESULT hr = m_directPlay->Open(&session->m_sessionDesc, DPOPEN_JOIN);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 732, hr, NULL);
        return NULL;
    }
    return CreatePlayer(shortName, longName, eventHandle);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00178a40, 0x3e)
i32 CNetMgr::EnumerateAllPlayers() {
    ClearPlayers();

    HRESULT hr = m_directPlay->EnumPlayers(NULL, &NetEnumPlayerCallback, this, DPENUMPLAYERS_ALL);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 778, hr, NULL);
        return hr;
    }
    return DP_OK;
}

RVA(0x00178a80, 0x73)
i32 CNetMgr::EnumerateSessionPlayers(CSession* session, DWORD flags) {
    ClearPlayers();

    GUID sessionGuid = session->m_sessionDesc.guidInstance;

    HRESULT hr = m_directPlay->EnumPlayers(&sessionGuid, &NetEnumPlayerCallback, this, flags);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 807, hr, NULL);
        return hr;
    }
    return DP_OK;
}

RVA(0x00178b00, 0x30)
BOOL __stdcall NetEnumPlayerCallback(
    DPID playerId,
    DWORD playerType,
    LPCDPNAME name,
    DWORD flags,
    LPVOID context
) {
    CNetMgr* manager = static_cast<CNetMgr*>(context);
    if (manager == NULL) {
        return FALSE;
    }
    manager->AddPlayer(playerId, name->lpszShortNameA, name->lpszLongNameA, flags);
    return TRUE;
}

RVA(0x00178b30, 0x140)
CPlayer*
CNetMgr::AddPlayer(DPID playerId, const char* shortName, const char* longName, DWORD flags) {
    CPlayer* node = new CPlayer();

    if (!node->Initialize(playerId, shortName, longName, flags)) {
        delete node;
        return NULL;
    }

    HRESULT hr = m_directPlay->SetPlayerData(node->GetPlayerId(), &node, sizeof(node), DPSET_LOCAL);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 876, hr, NULL);
        delete node;
        return NULL;
    }

    POSITION pos = m_players.AddTail(node);
    if (pos == NULL) {
        delete node;
        return NULL;
    }
    node->m_listPosition = pos;
    return node;
}

RVA(0x00178c70, 0x3d)
void CNetMgr::ClearPlayers() {
    POSITION pos = m_players.GetHeadPosition();
    while (pos != NULL) {
        delete static_cast<CPlayer*>(m_players.GetNext(pos));
    }
    m_players.RemoveAll();
    m_playerCursor = NULL;
    m_selectedPlayer = NULL;
}

RVA(0x00178cb0, 0x8b)
CPlayer* CNetMgr::CreatePlayer(const char* shortName, const char* longName, HANDLE eventHandle) {
    DPID playerId;
    DPNAME name;
    memset(&name, 0, sizeof(name));
    name.dwSize = sizeof(name);
    // DirectPlay's input record uses mutable string fields.
    name.lpszShortNameA = const_cast<char*>(shortName);
    name.lpszLongNameA = const_cast<char*>(longName);

    HRESULT hr = m_directPlay->CreatePlayer(&playerId, &name, eventHandle, NULL, 0, 0);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 955, hr, NULL);
        return NULL;
    }
    return AddPlayer(playerId, shortName, longName, 0);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00178d40, 0xdf)
void CNetMgr::PopulatePlayerList(HWND hList) {
    if (hList == NULL) {
        return;
    }

    ListBox_ResetContent(hList);

    CPlayer* player = GetFirstPlayer();

    while (player != NULL) {
        i32 itemIndex = ListBox_AddString(hList, player->GetFriendlyName());
        if (itemIndex != LB_ERR) {
            ListBox_SetItemData(hList, itemIndex, player);
        }

        player = GetNextPlayer();
    }
}

RVA(0x00178e20, 0x33)
b32 CNetMgr::RemovePlayer(CPlayer* player) {
    if (player == NULL) {
        return false;
    }

    POSITION pos = player->m_listPosition;
    delete player;
    if (pos != NULL) {
        m_players.RemoveAt(pos);
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00178e60, 0x23)
b32 CNetMgr::RemovePlayerById(DPID playerId) {
    CPlayer* player = GetPlayerNodeData(playerId);
    if (player != NULL) {
        return RemovePlayer(player);
    }
    return false;
}

RVA(0x00178e90, 0x20)
CPlayer* CNetMgr::FindPlayerById(DPID playerId) {
    POSITION pos = m_players.GetHeadPosition();
    while (pos != NULL) {
        CPlayer* entry = static_cast<CPlayer*>(m_players.GetNext(pos));
        if (entry->GetPlayerId() == playerId) {
            return entry;
        }
    }
    return NULL;
}

RVA(0x00178eb0, 0x3f)
CPlayer* CNetMgr::GetPlayerNodeData(DPID playerId) {
    CPlayer* player = NULL;
    DWORD dataSize = sizeof(player);
    HRESULT hr = m_directPlay->GetPlayerData(playerId, &player, &dataSize, DPGET_LOCAL);
    return hr != DP_OK ? NULL : player;
}

static inline DPID PlayerIdOf(CPlayer* player) {
    return player ? player->GetPlayerId() : 0;
}

RVA(0x00178ef0, 0x5c)
i32 CNetMgr::Send(
    CPlayer* sender,
    CPlayer* recipient,
    DWORD flags,
    void* message,
    DWORD messageSize
) {
    DPID senderId = PlayerIdOf(sender);
    DPID recipientId = PlayerIdOf(recipient);
    HRESULT hr = m_directPlay->Send(senderId, recipientId, flags, message, messageSize);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 1133, hr, NULL);
    }
    return hr;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00178f50, 0x63)
i32 CNetMgr::SendEx(
    DPID senderId,
    DPID recipientId,
    DWORD flags,
    LPVOID message,
    DWORD messageSize,
    DWORD priority,
    DWORD timeoutMs,
    LPVOID context,
    LPDWORD messageId
) {
    HRESULT hr = m_directPlay->SendEx(
        senderId,
        recipientId,
        flags,
        message,
        messageSize,
        priority,
        timeoutMs,
        context,
        messageId
    );
    if (hr != DP_OK && hr != DPERR_PENDING) {
        ReportError(NETMGR_FILE, 1153, hr, NULL);
    }
    return hr;
}

RVA(0x00178fc0, 0x44)
i32 CNetMgr::SendById(
    DPID senderId,
    DPID recipientId,
    DWORD flags,
    void* message,
    DWORD messageSize
) {
    HRESULT hr = m_directPlay->Send(senderId, recipientId, flags, message, messageSize);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 1170, hr, NULL);
    }
    return hr;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00179010, 0x78)
i32 CNetMgr::Receive(
    CPlayer* sender,
    CPlayer* recipient,
    DWORD flags,
    void* message,
    LPDWORD messageSize
) {
    DPID senderId = PlayerIdOf(sender);
    DPID recipientId = PlayerIdOf(recipient);
    HRESULT hr = m_directPlay->Receive(&senderId, &recipientId, flags, message, messageSize);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 1207, hr, NULL);
    }
    return hr;
}

RVA(0x00179090, 0x4c)
i32 CNetMgr::BroadcastFrom(CPlayer* sender, DWORD flags, void* message, DWORD messageSize) {
    DPID senderId = PlayerIdOf(sender);
    HRESULT hr = m_directPlay->Send(senderId, DPID_ALLPLAYERS, flags, message, messageSize);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 1242, hr, NULL);
    }
    return hr;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001790e0, 0x4f)
b32 CNetMgr::RemoveSessionListing(CSession* node) {
    if (node == NULL) {
        return false;
    }
    if (m_selectedSession == node) {
        m_selectedSession = NULL;
    }
    m_directPlay->Close();
    POSITION pos = node->m_listPosition;
    delete node;
    if (pos != NULL) {
        m_sessionListings.RemoveAt(pos);
    }
    return true;
}

RVA(0x00179130, 0x5d)
b32 CNetMgr::GetCaps(LPDPCAPS caps, DWORD flags) {
    if (caps == NULL) {
        return false;
    }

    memset(caps, 0, sizeof(*caps));
    caps->dwSize = sizeof(*caps);
    HRESULT hr = m_directPlay->GetCaps(caps, flags);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 1322, hr, NULL);
        return false;
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00179190, 0x84)
b32 CNetMgr::GetPlayerCaps(CPlayer* player, LPDPCAPS caps, DWORD flags) {
    if (!player) {
        return false;
    }
    if (!player->GetPlayerId()) {
        return false;
    }
    if (!caps) {
        return false;
    }
    memset(caps, 0, sizeof(*caps));
    caps->dwSize = sizeof(*caps);
    DPID playerId = player->GetPlayerId();
    HRESULT hr = m_directPlay->GetPlayerCaps(playerId, caps, flags);
    if (hr != DP_OK) {
        ReportError(NETMGR_FILE, 1363, hr, NULL);
        return false;
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00179220, 0x1d)
i32 CNetMgr::GetMaxPlayers() {
    DPCAPS caps;
    return GetCaps(&caps, 0) ? caps.dwMaxPlayers : 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00179240, 0x22)
i32 CNetMgr::GetConnectionLatency(DWORD flags) {
    DPCAPS caps;
    return GetCaps(&caps, flags) ? caps.dwLatency : 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00179270, 0x89)
CNetProviderNode* CNetMgr::FindProvider(i32 providerKind) {
    CNetProviderNode* provider = GetFirstProvider();
    while (provider) {
        switch (providerKind) {
            case NETPROVIDER_FIND_TCPIP:
                if (provider->IsTcpIpProvider()) {
                    return provider;
                }
                break;
            case NETPROVIDER_FIND_IPX:
                if (provider->IsIpxProvider()) {
                    return provider;
                }
                break;
            case NETPROVIDER_FIND_ENGAGE:
                if (provider->IsEngageProvider()) {
                    return provider;
                }
                break;
        }

        provider = GetNextProvider();
    }
    return NULL;
}

RVA(0x00179300, 0x20)
CString CNetProviderNode::ProviderName() {
    return m_providerName;
}

RVA_COMPGEN(0x00179320, 0x1e, ??_GCNetProviderNode@@UAEPAXI@Z)
RVA(0x00179340, 0x48)
CNetProviderNode::~CNetProviderNode() {
    m_providerGuid = NULL;
    m_listPosition = NULL;
}

RVA_COMPGEN(0x00179390, 0x1e, ??_GCSession@@UAEPAXI@Z)

RVA(0x001793b0, 0x46)
CSession::~CSession() {
    FreeSessionStrings();
}

RVA_COMPGEN(0x00179400, 0x1e, ??_GCPlayer@@UAEPAXI@Z)

RVA(0x00179420, 0x8a)
CPlayer::~CPlayer() {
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
