#include <StdAfx.h>

#include <rva.h>

#include <NetMgr/NetGuids.h>
#include <NetMgr/NetMgr.h>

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
