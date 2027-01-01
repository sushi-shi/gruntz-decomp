#include <StdAfx.h>

#include <rva.h>

#include <NetMgr/NetMgr.h>

#include <dplay.h>

RVA(0x001796c0, 0x3f)
b32 CPlayer::Init(DPID playerId, const char* shortName, const char* longName, DWORD flags) {
    m_playerId = playerId;
    m_friendlyName = shortName;
    m_formalName = longName;
    m_flags = flags;
    m_ownedBufferA = NULL;
    m_reserved = 0;
    m_ownedBufferB = NULL;
    return true;
}
