#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/ConMgr.h>
#include <NetMgr/NetConnectionType.h>

RVA(0x00037910, 0x70)
b32 CConMgr::Init(i32 connectionType) {
    m_connectionType = static_cast<NetConnectionType>(connectionType);
    switch (connectionType) {
        case NETCONN_IPX:
            if (AddIpxCons()) {
                break;
            }
            return false;
        case NETCONN_TCPIP:
            if (AddTcpIpCons()) {
                break;
            }
            return false;
        case NETCONN_MODEM:
            if (AddModemCons()) {
                break;
            }
            return false;
        case NETCONN_SERIAL:
            if (AddSerialCons()) {
                break;
            }
            return false;
        case NETCONN_GENERIC:
            if (AddOtherCons()) {
                break;
            }
            return false;
        default:
            return false;
    }
    return true;
}
