#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/LatencyList.h>
#include <NetMgr/NetConnectionType.h>

RVA(0x00037910, 0x70)
i32 CLatencyList::Dispatch(i32 mode) {
    m_mode = mode;
    NetConnectionType connectionType = static_cast<NetConnectionType>(mode);
    switch (connectionType) {
        case NETCONN_IPX:
            if (PopulateIpxOptions()) {
                break;
            }
            return 0;
        case NETCONN_TCPIP:
            if (PopulateTcpIpOptions()) {
                break;
            }
            return 0;
        case NETCONN_MODEM:
            if (PopulateModemOptions()) {
                break;
            }
            return 0;
        case NETCONN_SERIAL:
            if (PopulateSerialOptions()) {
                break;
            }
            return 0;
        case NETCONN_GENERIC:
            if (PopulateGenericOptions()) {
                break;
            }
            return 0;
        default:
            return 0;
    }
    return 1;
}
