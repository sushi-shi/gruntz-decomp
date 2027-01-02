#ifndef GRUNTZ_NET_CONMGR_H
#define GRUNTZ_NET_CONMGR_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>

GZ_ENUM_BEGIN(NetConnectionType)
    NETCONN_NONE = 0,
    NETCONN_IPX = 1,
    NETCONN_TCPIP = 2,
    NETCONN_MODEM = 3,
    NETCONN_SERIAL = 4,
    NETCONN_OTHER = 5
GZ_ENUM_END(NetConnectionType)

class CConInfo {
public:
    CConInfo() {
        m_name.Empty();
        m_cmdDelay = 0;
        m_resendDelay = 0;
    }

    RVA(0x000379f0, 0x57)
    ~CConInfo() {
        m_name.Empty();
        m_cmdDelay = 0;
        m_resendDelay = 0;
    }

    b32 Init(const char* name, unsigned long cmdDelay, unsigned long resendDelay) {
        m_name = name;
        m_cmdDelay = cmdDelay;
        m_resendDelay = resendDelay;
        return true;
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

class CConMgr {
public:
    CConMgr() {
        m_connectionType = NETCONN_NONE;
    }

    RVA(0x000c5280, 0x49)
    ~CConMgr() {
        Term();
    }

    b32 Init(i32 connectionType);

    void Term();

private:
    CConInfo* AddCon(const char* name, unsigned long cmdDelay, unsigned long resendDelay);

    b32 AddIpxCons();

    b32 AddTcpIpCons();

    b32 AddModemCons();

    b32 AddSerialCons();

    b32 AddOtherCons();

public:
    i32 FillComboBox(HWND hDlg, u32 ctrlId);
    b32 UpdateComboBox(HWND hDlg, u32 ctrlId, unsigned long cmdDelay, unsigned long resendDelay);
    b32 GetSelItemData(HWND hDlg, i32 ctrlId, i32* cmdDelay, i32* resendDelay);

    CPtrList m_list;
    NetConnectionType m_connectionType;
};

#endif // GRUNTZ_NET_CONMGR_H
