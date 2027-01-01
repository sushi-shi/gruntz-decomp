#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/LatencyList.h>
#include <NetMgr/NetConnectionType.h>

RVA(0x00037910, 0x70)
b32 CLatencyList::PopulateOptions(NetConnectionType connectionType) {
    m_connectionType = connectionType;
    switch (connectionType) {
        case NETCONN_IPX:
            if (PopulateIpxOptions()) {
                break;
            }
            return false;
        case NETCONN_TCPIP:
            if (PopulateTcpIpOptions()) {
                break;
            }
            return false;
        case NETCONN_MODEM:
            if (PopulateModemOptions()) {
                break;
            }
            return false;
        case NETCONN_SERIAL:
            if (PopulateSerialOptions()) {
                break;
            }
            return false;
        case NETCONN_GENERIC:
            if (PopulateGenericOptions()) {
                break;
            }
            return false;
        default:
            return false;
    }
    return true;
}
