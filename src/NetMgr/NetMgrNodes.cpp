#include <StdAfx.h>

#include <rva.h>

#include <NetMgr/NetGuids.h>
#include <NetMgr/NetMgr.h>
#include <NetMgr/NetProviderNode.h>
#include <SafeDelete.h>

#include <dplay.h>
#include <objbase.h>
#include <string.h>

RVA(0x001794b0, 0x21)
b32 CNetProviderNode::IsIpxProvider() {
    if (m_providerGuid == NULL) {
        return false;
    }
    return IsEqualGUID(*m_providerGuid, g_directPlayIpxProviderGuid);
}

RVA(0x001794e0, 0x21)
b32 CNetProviderNode::IsTcpIpProvider() {
    if (m_providerGuid == NULL) {
        return false;
    }
    return IsEqualGUID(*m_providerGuid, g_directPlayTcpIpProviderGuid);
}

RVA(0x00179510, 0x21)
b32 CNetProviderNode::IsModemProvider() {
    if (m_providerGuid == NULL) {
        return false;
    }
    return IsEqualGUID(*m_providerGuid, g_directPlayModemProviderGuid);
}

RVA(0x00179540, 0x21)
b32 CNetProviderNode::IsSerialProvider() {
    if (m_providerGuid == NULL) {
        return false;
    }
    return IsEqualGUID(*m_providerGuid, g_directPlaySerialProviderGuid);
}

RVA(0x00179570, 0x21)
b32 CNetProviderNode::IsEngageProvider() {
    if (m_providerGuid == NULL) {
        return false;
    }
    return IsEqualGUID(*m_providerGuid, g_directPlayEngageProviderGuid);
}

RVA(0x001795a0, 0xdb)
b32 CSession::Initialize(LPCDPSESSIONDESC2 sessionDesc) {
    if (sessionDesc == NULL) {
        return false;
    }
    memcpy(&m_sessionDesc, sessionDesc, sizeof(*sessionDesc));
    m_sessionDesc.dwSize = sizeof(m_sessionDesc);
    m_sessionDesc.lpszSessionNameA = NULL;
    m_sessionDesc.lpszPasswordA = NULL;
    if (sessionDesc->lpszSessionNameA && strlen(sessionDesc->lpszSessionNameA)) {
        m_sessionDesc.lpszSessionNameA = new char[strlen(sessionDesc->lpszSessionNameA) + 8];
        strcpy(m_sessionDesc.lpszSessionNameA, sessionDesc->lpszSessionNameA);
    }
    if (sessionDesc->lpszPasswordA && strlen(sessionDesc->lpszPasswordA)) {
        m_sessionDesc.lpszPasswordA = new char[strlen(sessionDesc->lpszPasswordA) + 8];
        strcpy(m_sessionDesc.lpszPasswordA, sessionDesc->lpszPasswordA);
    }
    return true;
}

RVA(0x00179680, 0x3a)
void CSession::FreeSessionStrings() {
    SAFE_DELETE_ARRAY(m_sessionDesc.lpszSessionNameA);
    SAFE_DELETE_ARRAY(m_sessionDesc.lpszPasswordA);
    m_sessionDesc.dwSize = 0;
}

RVA(0x001796c0, 0x3f)
b32 CPlayer::Initialize(DPID playerId, const char* shortName, const char* longName, DWORD flags) {
    m_playerId = playerId;
    m_friendlyName = shortName;
    m_formalName = longName;
    m_flags = flags;
    m_ownedBufferA = NULL;
    m_reserved1c = 0;
    m_ownedBufferB = NULL;
    return true;
}
