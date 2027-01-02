#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/ConMgr.h>

#include <Enums.h>

#include <stddef.h>
#include <windowsx.h>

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
        case NETCONN_OTHER:
            if (AddOtherCons()) {
                break;
            }
            return false;
        default:
            return false;
    }
    return true;
}

RVA(0x000379a0, 0x3d)
void CConMgr::Term() {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CConInfo* node = static_cast<CConInfo*>(m_list.GetNext(pos));
        delete node;
    }
    m_list.RemoveAll();
    m_connectionType = NETCONN_NONE;
}

RVA(0x00037a70, 0x9a)
CConInfo* CConMgr::AddCon(const char* name, unsigned long cmdDelay, unsigned long resendDelay) {
    CConInfo* node = new CConInfo;
    if (!node->Init(name, cmdDelay, resendDelay)) {
        delete node;
        return NULL;
    }
    m_list.AddTail(node);
    return node;
}

RVA(0x00037b40, 0xb3)
b32 CConMgr::AddIpxCons() {
    if (!AddCon("Automatic", 0, 0)) {
        return false;
    }
    if (!AddCon("Very Low Latency [ping < 50]", 2, 10)) {
        return false;
    }
    if (!AddCon("Low Latency [ping < 100]", 4, 10)) {
        return false;
    }
    if (!AddCon("Medium Latency [ping < 200]", 6, 10)) {
        return false;
    }
    if (!AddCon("Medium-High [ping < 250]", 8, 10)) {
        return false;
    }
    if (!AddCon("High Latency [ping < 400]", 12, 10)) {
        return false;
    }
    if (!AddCon("Very High Latency [ping < 550]", 16, 10)) {
        return false;
    }
    return AddCon("Last Resort", 24, 10) != NULL;
}

RVA(0x00037c30, 0xb3)
b32 CConMgr::AddTcpIpCons() {
    if (!AddCon("Automatic", 0, 0)) {
        return false;
    }
    if (!AddCon("Very Low Latency [ping < 50]", 2, 10)) {
        return false;
    }
    if (!AddCon("Low Latency [ping < 100]", 4, 10)) {
        return false;
    }
    if (!AddCon("Medium Latency [ping < 200]", 6, 20)) {
        return false;
    }
    if (!AddCon("Medium-High [ping < 250]", 8, 30)) {
        return false;
    }
    if (!AddCon("High Latency [ping < 400]", 12, 30)) {
        return false;
    }
    if (!AddCon("Very High Latency [ping < 550]", 16, 30)) {
        return false;
    }
    return AddCon("Last Resort", 24, 30) != NULL;
}

RVA(0x00037d20, 0xb3)
b32 CConMgr::AddModemCons() {
    if (!AddCon("Automatic", 0, 0)) {
        return false;
    }
    if (!AddCon("Very Low Latency [ping < 50]", 2, 30)) {
        return false;
    }
    if (!AddCon("Low Latency [ping < 100]", 4, 30)) {
        return false;
    }
    if (!AddCon("Medium Latency [ping < 200]", 6, 30)) {
        return false;
    }
    if (!AddCon("Medium-High [ping < 250]", 8, 30)) {
        return false;
    }
    if (!AddCon("High Latency [ping < 400]", 12, 30)) {
        return false;
    }
    if (!AddCon("Very High Latency [ping < 550]", 16, 30)) {
        return false;
    }
    return AddCon("Last Resort", 24, 30) != NULL;
}

RVA(0x00037e10, 0xb3)
b32 CConMgr::AddSerialCons() {
    if (!AddCon("Automatic", 0, 0)) {
        return false;
    }
    if (!AddCon("Very Low Latency [ping < 50]", 2, 30)) {
        return false;
    }
    if (!AddCon("Low Latency [ping < 100]", 4, 30)) {
        return false;
    }
    if (!AddCon("Medium Latency [ping < 200]", 6, 30)) {
        return false;
    }
    if (!AddCon("Medium-High [ping < 250]", 8, 30)) {
        return false;
    }
    if (!AddCon("High Latency [ping < 400]", 12, 30)) {
        return false;
    }
    if (!AddCon("Very High Latency [ping < 550]", 16, 30)) {
        return false;
    }
    return AddCon("Last Resort", 24, 30) != NULL;
}

RVA(0x00037f00, 0xb3)
b32 CConMgr::AddOtherCons() {
    if (!AddCon("Automatic", 0, 0)) {
        return false;
    }
    if (!AddCon("Very Low Latency [ping < 50]", 2, 30)) {
        return false;
    }
    if (!AddCon("Low Latency [ping < 100]", 4, 30)) {
        return false;
    }
    if (!AddCon("Medium Latency [ping < 200]", 6, 30)) {
        return false;
    }
    if (!AddCon("Medium-High [ping < 250]", 8, 30)) {
        return false;
    }
    if (!AddCon("High Latency [ping < 400]", 12, 30)) {
        return false;
    }
    if (!AddCon("Very High Latency [ping < 550]", 16, 30)) {
        return false;
    }
    return AddCon("Last Resort", 24, 30) != NULL;
}

RVA(0x00037ff0, 0xe7)
i32 CConMgr::FillComboBox(HWND hDlg, u32 ctrlId) {
    if (m_list.GetCount() <= 0) {
        return 0;
    }
    HWND combo = GetDlgItem(hDlg, ctrlId);
    if (combo == NULL) {
        return 0;
    }
    ComboBox_ResetContent(combo);
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CConInfo* node = static_cast<CConInfo*>(m_list.GetNext(pos));
        i32 data = MAKELONG(node->GetCmdDelay(), node->GetResendDelay());
        i32 idx = ComboBox_AddString(combo, static_cast<LPCTSTR>(node->GetName()));
        if (idx != CB_ERR) {
            ComboBox_SetItemData(combo, idx, data);
        }
    }
    return m_list.GetCount();
}

RVA(0x00038150, 0x91)
b32 CConMgr::UpdateComboBox(
    HWND hDlg,
    u32 ctrlId,
    unsigned long cmdDelay,
    unsigned long resendDelay
) {
    HWND combo = GetDlgItem(hDlg, ctrlId);
    if (combo == NULL) {
        return false;
    }
    b32 searching = true;
    i32 i = 0;
    while (searching) {
        i32 data = ComboBox_GetItemData(combo, i);
        if (data != CB_ERR) {
            unsigned long itemCmdDelay = LOWORD(data);
            unsigned long itemResendDelay = HIWORD(data);
            if (itemCmdDelay == cmdDelay && itemResendDelay == resendDelay) {
                if (ComboBox_GetCurSel(combo) != i) {
                    ComboBox_SetCurSel(combo, i);
                }
                return true;
            }
        } else {
            searching = false;
        }
        i++;
    }
    return false;
}

RVA(0x00038220, 0x73)
b32 CConMgr::GetSelItemData(HWND hDlg, i32 ctrlId, i32* cmdDelay, i32* resendDelay) {
    HWND combo = GetDlgItem(hDlg, ctrlId);
    if (combo == NULL) {
        return false;
    }
    i32 sel = ComboBox_GetCurSel(combo);
    if (sel == CB_ERR) {
        return false;
    }
    i32 data = ComboBox_GetItemData(combo, sel);
    if (data == CB_ERR) {
        return false;
    }
    *cmdDelay = LOWORD(data);
    *resendDelay = HIWORD(data);
    return true;
}
