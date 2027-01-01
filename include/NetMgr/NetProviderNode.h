#ifndef NET_NETPROVIDERNODE_H
#define NET_NETPROVIDERNODE_H

#include <rva.h>

#include <Ints.h>
#include <Wap32/Object.h>

struct CNetProviderNode : public CObject {
    GUID* m_providerGuid;
    CString m_providerName;
    __POSITION* m_listPosition;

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

    i32 IsIpxProvider();
    i32 IsTcpIpProvider();
    i32 IsModemProvider();
    i32 IsSerialProvider();
    i32 IsEngageProvider();
};

#endif // NET_NETPROVIDERNODE_H
