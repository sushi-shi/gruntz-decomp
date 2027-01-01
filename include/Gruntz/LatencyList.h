#ifndef GRUNTZ_NET_LATENCYLIST_H
#define GRUNTZ_NET_LATENCYLIST_H

#include <rva.h>

#include <Ints.h>
#include <NetMgr/NetConnectionType.h>

struct CLatencyNode {
    CLatencyNode() {
        m_name.Empty();
        m_cmdDelay = 0;
        m_resendDelay = 0;
    }

    RVA(0x000379f0, 0x57)
    ~CLatencyNode() {
        m_name.Empty();
        m_cmdDelay = 0;
        m_resendDelay = 0;
    }

    RVA(0x00038120, 0x1d)
    CString GetName() {
        return m_name;
    }
    i32 GetCmdDelay() const {
        return m_cmdDelay;
    }
    i32 GetResendDelay() const {
        return m_resendDelay;
    }

    CString m_name;
    i32 m_cmdDelay;
    i32 m_resendDelay;
};

class CLatencyList {
public:
    CLatencyList() {
        m_connectionType = NETCONN_NONE;
    }

    RVA(0x000c5280, 0x49)
    ~CLatencyList() {
        Clear();
    }

    b32 PopulateOptions(NetConnectionType connectionType);

    void Clear();
    CLatencyNode* AddNode(const char* name, i32 cmdDelay, i32 resendDelay);

    b32 PopulateIpxOptions();
    b32 PopulateTcpIpOptions();
    b32 PopulateModemOptions();
    b32 PopulateSerialOptions();
    b32 PopulateGenericOptions();

    i32 FillCombo(HWND hDlg, i32 ctrlId);
    b32 SelectItem(HWND hDlg, i32 ctrlId, i32 cmdDelay, i32 resendDelay);
    b32 GetSelItemData(HWND hDlg, i32 ctrlId, i32* cmdDelay, i32* resendDelay);

    CPtrList m_list;
    NetConnectionType m_connectionType;
};

#endif // GRUNTZ_NET_LATENCYLIST_H
