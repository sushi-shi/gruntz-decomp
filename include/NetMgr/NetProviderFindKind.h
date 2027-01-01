#ifndef GRUNTZ_NET_NETPROVIDERFINDKIND_H
#define GRUNTZ_NET_NETPROVIDERFINDKIND_H

#include <Enums.h>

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

#endif // GRUNTZ_NET_NETPROVIDERFINDKIND_H
