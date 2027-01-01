#include <StdAfx.h>

#include <rva.h>

#include <NetMgr/NetMgr.h>
#include <SafeDelete.h>

#include <dplay.h>
#include <string.h>

RVA(0x001795a0, 0xdb)
b32 CSession::Init(LPCDPSESSIONDESC2 sessionDesc) {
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
void CSession::Term() {
    SAFE_DELETE_ARRAY(m_sessionDesc.lpszSessionNameA);
    SAFE_DELETE_ARRAY(m_sessionDesc.lpszPasswordA);
    m_sessionDesc.dwSize = 0;
}
