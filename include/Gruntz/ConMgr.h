#ifndef GRUNTZ_NET_CONMGR_H
#define GRUNTZ_NET_CONMGR_H

#include <rva.h>

#include <Ints.h>
#include <NetMgr/NetConnectionType.h>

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

private:
    b32 AddIpxCons();

private:
    b32 AddTcpIpCons();

private:
    b32 AddModemCons();

private:
    b32 AddSerialCons();

private:
    b32 AddOtherCons();

public:
    i32 FillComboBox(HWND hDlg, u32 ctrlId);
    b32 SelectItem(HWND hDlg, i32 ctrlId, i32 cmdDelay, i32 resendDelay);
    b32 GetSelItemData(HWND hDlg, i32 ctrlId, i32* cmdDelay, i32* resendDelay);

    CPtrList m_list;
    NetConnectionType m_connectionType;
};

#endif // GRUNTZ_NET_CONMGR_H
