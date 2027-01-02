#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/MultiStartDlg.h>

#include <Enums.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/ColorTintRef.h>
#include <Gruntz/CommandMgr.h>
#include <Gruntz/ConMgr.h>
#include <Gruntz/CustomMapSelection.h>
#include <Gruntz/Dialogs.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Multi.h>
#include <Gruntz/MultiStartDlgCtrlId.h>
#include <Gruntz/NetLobbyCtrlId.h>
#include <Gruntz/NetMsgId.h>
#include <Gruntz/PlayerSlot.h>
#include <Ints.h>
#include <NetMgr/NetMgr.h>
#include <RegMgr/RegMgr.h>
#include <RezMgr/rezmgr.h>

#include <stdio.h>
#include <string.h>
#include <windowsx.h>

RVA_DYNINIT(0x000c1690, 0xa, g_computerNames)
RVA_DYNINIT(0x000c16b0, 0x3d, g_computerNames)
RVA_DYNINIT(0x000c1700, 0xe, g_computerNames)
RVA_DYNINIT(0x000c1720, 0x14, g_computerNames)
DATA(0x0024bdb0)
CString g_computerNames[PLAYER_SLOT_COUNT] = {"Beefy", "Zed", "Serra", "Jebediah"};

DATA(0x0024bdc0)
WNDPROC g_savedMultiMapEditProc = NULL;

DATA(0x0024bd5c)
CMulti* g_multi;

DATA(0x0024bdc4)
b32 g_updateBusy = false;
DATA(0x0024bdc8)
i32 g_netStatsTick = 0;
DATA(0x0024bdcc)
i32 g_latencyDisplayTick = 0;

static LRESULT CALLBACK MultiMapComboEditProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

RVA(0x000c1750, 0x88)
CMultiStartDlg::CMultiStartDlg(CGruntzMgr* gameManager, CWnd* pParent) : CDialog(IDD, pParent) {
    m_gameManager = gameManager;
    m_usesCustomMap = false;
    m_latencyList = NULL;
    g_multi = static_cast<CMulti*>(g_pGruntzMgr->GetCurrentState());
}

RVA_COMPGEN(0x000c1810, 0x1e, ??_GCMultiStartDlg@@UAEPAXI@Z)

RVA(0x000c1840, 0x16e)
b32 CMultiStartDlg::InitMapControls() {
    CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MAPLIST));
    if (mapList == NULL) {
        return false;
    }
    CRezDir* maps = m_gameManager->GetRezMgr()->GetDirFromPath("GAME_MULTI");
    if (maps == NULL) {
        return false;
    }
    CRezItm* entry = maps->GetFirstItem(maps->GetFirstType());
    while (entry != NULL) {
        CString name(entry->GetName());
        name.MakeLower();
        mapList->AddString(name);
        entry = maps->GetNextItem(entry);
    }
    CEdit* mapEdit = static_cast<CEdit*>(GetDlgItem(IDC_MAPLIST)->GetWindow(GW_CHILD));
    if (mapEdit == NULL) {
        return false;
    }
    mapEdit->SetReadOnly(true);
    mapList->SetCurSel(0);
    HWND editHwnd = mapEdit->GetSafeHwnd();
    g_savedMultiMapEditProc = reinterpret_cast<WNDPROC>(GetWindowLongA(editHwnd, GWL_WNDPROC));
    SetWindowLongA(editHwnd, GWL_WNDPROC, reinterpret_cast<LONG>(MultiMapComboEditProc));
    OnSelchangeMaplist();
    return true;
}

RVA(0x000c1a10, 0x70)
static LRESULT CALLBACK MultiMapComboEditProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_SETTEXT) {
        if (strcmp("", reinterpret_cast<LPCTSTR>(lParam)) == 0) {
            return 0;
        }
    }
    return CallWindowProcA(g_savedMultiMapEditProc, hWnd, msg, wParam, lParam);
}

RVA(0x000c1aa0, 0x2f8)
b32 CMultiStartDlg::UpdateMapControls() {
    if (g_multi->IsHost()) {
        CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MAPLIST));
        CWnd* mapEdit = GetDlgItem(IDC_MAPLIST)->GetWindow(GW_CHILD);
        CWnd* customButton = GetDlgItem(IDC_LOAD_CUSTOM);
        CWnd* helpButton = GetDlgItem(IDC_MULTIHELP);
        if (!mapEdit) {
            return false;
        }
        if (!mapList) {
            return false;
        }
        if (!customButton) {
            return false;
        }
        if (!helpButton) {
            return false;
        }
        i32 localSlot = GetLocalSlot();
        b32 ready = m_gameManager->GetPlayer(localSlot).IsReady();
        mapList->EnableWindow(!ready);
        customButton->EnableWindow(!ready);
        helpButton->EnableWindow(false);
    } else {
        CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MAPLIST));
        CWnd* mapEdit = GetDlgItem(IDC_MAPLIST)->GetWindow(GW_CHILD);
        CWnd* customButton = GetDlgItem(IDC_LOAD_CUSTOM);
        CWnd* helpButton = GetDlgItem(IDC_MULTIHELP);
        if (!mapEdit) {
            return false;
        }
        if (!mapList) {
            return false;
        }
        if (!customButton) {
            return false;
        }
        if (!helpButton) {
            return false;
        }
        mapList->SetCurSel(-1);
        m_usesCustomMap = g_multi->UsesCustomLevel();
        if (m_usesCustomMap) {
            mapEdit->SetWindowTextA(g_multi->GetCustomLevelName());
        } else {
            CString currentName;
            mapEdit->GetWindowTextA(currentName);
            if (currentName.Compare(g_multi->GetLevelName())) {
                mapEdit->SetWindowTextA(g_multi->GetLevelName());
            }
        }
        mapList->EnableWindow(false);
        customButton->EnableWindow(false);
        helpButton->EnableWindow(false);
    }
    return true;
}

RVA(0x000c1e60, 0x115)
b32 CMultiStartDlg::InitNetControls() {
    m_latencyList = new CConMgr;
    CMulti* multi = g_multi;
    NetConnectionType connectionType = NETCONN_OTHER;
    CNetService* provider = multi->GetNetMgr()->GetSelectedProvider();
    if (multi->IsLobbyLaunch()) {
        connectionType = NETCONN_TCPIP;
    } else if (provider) {
        if (provider->IsIpxProvider()) {
            connectionType = NETCONN_IPX;
        }
        if (provider->IsTcpIpProvider()) {
            connectionType = NETCONN_TCPIP;
        }
        if (provider->IsModemProvider()) {
            connectionType = NETCONN_MODEM;
        }
        if (provider->IsSerialProvider()) {
            connectionType = NETCONN_SERIAL;
        }
    }
    m_latencyList->Init(connectionType);
    HWND dialogHwnd = GetSafeHwnd();
    m_latencyList->FillComboBox(dialogHwnd, IDC_NETLIST);
    m_latencyList->UpdateComboBox(dialogHwnd, IDC_NETLIST, 0, 0);
    g_multi->m_dynCmdDelay = true;
    return true;
}

RVA(0x000c1fd0, 0x99)
b32 CMultiStartDlg::UpdateNetControls() {
    CWnd* netList = GetDlgItem(IDC_NETLIST);
    if (netList == NULL) {
        return false;
    }
    CMulti* multi = g_multi;
    if (multi->IsHost()) {
        i32 localSlot = GetLocalSlot();
        netList->EnableWindow(!m_gameManager->GetPlayer(localSlot).IsReady());
    } else {
        netList->EnableWindow(false);
    }
    HWND dialogHwnd = GetSafeHwnd();
    if (g_multi->IsDynCmdDelay()) {
        m_latencyList->UpdateComboBox(dialogHwnd, IDC_NETLIST, 0, 0);
    } else {
        m_latencyList->UpdateComboBox(
            dialogHwnd,
            IDC_NETLIST,
            g_multi->GetCmdDelay(),
            g_multi->GetResendDelay()
        );
    }
    return true;
}

RVA(0x000c20a0, 0x45a)
void CMultiStartDlg::DoDataExchange(CDataExchange* pDX) {
    CRegMgr* reg = g_pGruntzMgr->GetSettings();
    if (!pDX->m_bSaveAndValidate) {
        GetDlgItem(IDC_GAME_NAME)->SetWindowTextA(g_multi->GetSessionName());
        NetLobby::g_curDlg = GetSafeHwnd();
        if (!InitMapControls()) {
            return;
        }
        if (!InitNetControls()) {
            return;
        }
        i32 i;
        for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CComboBox* typeCombo = GetTypeComboBox(i);
            typeCombo->AddString("None");
            typeCombo = GetTypeComboBox(i);
            typeCombo->AddString("Computer (easy)");
            typeCombo = GetTypeComboBox(i);
            typeCombo->AddString("Computer (normal)");
            typeCombo = GetTypeComboBox(i);
            typeCombo->AddString("Computer (difficult)");
            typeCombo = GetTypeComboBox(i);
            typeCombo->AddString("Human");
        }
        for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CEdit* nameControl = GetNameEditCtrl(i);
            if (nameControl != NULL) {
                nameControl->LimitText(9);
            }
        }
        static_cast<CEdit*>(GetDlgItem(IDC_MULTI_CHAT_INPUT))->LimitText(100);
        CustomMapSelection customFlag = static_cast<CustomMapSelection>(
            reg->Get("CustomMultiMap", IDX(CUSTOM_MAP_UNINITIALIZED))
        );
        if (g_multi->IsHost() && customFlag != CUSTOM_MAP_UNINITIALIZED) {
            char mapName[256];
            DWORD size = sizeof(mapName);
            reg->Get("LastMultiMap", mapName, size, "");
            m_usesCustomMap = customFlag;
            if (customFlag != CUSTOM_MAP_STANDARD) {
                char path[256];
                sprintf(path, "custom\\%s", mapName);
                FILE* file = fopen(path, "rb");
                if (file != NULL) {
                    CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MAPLIST));
                    CWnd* mapEdit = mapList->GetWindow(GW_CHILD);
                    if (mapEdit == NULL) {
                        return;
                    }
                    mapEdit->SetWindowTextA(mapName);
                    g_multi->m_usesCustomLevel = true;
                    g_multi->m_customLevelName = mapName;
                    g_multi->m_builtInLevelName = "";
                    fclose(file);
                }
            } else {
                CWnd* mapEdit = GetDlgItem(IDC_MAPLIST)->GetWindow(GW_CHILD);
                if (mapEdit == NULL) {
                    return;
                }
                mapEdit->SetWindowTextA(mapName);
                g_multi->m_usesCustomLevel = false;
                g_multi->m_customLevelName = "";
                g_multi->m_builtInLevelName = mapName;
            }
        }
        g_netMessageEditHwnd = GetDlgItem(IDC_MULTI_CHAT_LOG)->GetSafeHwnd();
        g_multi->GetNetMgr()->m_selectedPlayer = NULL;
        g_multi->ReceiveMessages();
        if (!UpdateMapControls()) {
            return;
        }
        if (!UpdateNetControls()) {
            return;
        }
        if (!UpdatePlayers(true)) {
            return;
        }
    } else {
        CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MAPLIST));
        CWnd* mapEdit = mapList->GetWindow(GW_CHILD);
        if (mapEdit == NULL) {
            return;
        }
        mapEdit->GetWindowTextA(m_mapName);
        if (g_multi->IsHost()) {
            reg->Set("LastMultiMap", m_mapName);
            reg->Set("CustomMultiMap", m_usesCustomMap);
        }
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CEdit* nameControl = GetNameEditCtrl(i);
            if (nameControl != NULL) {
                CString name;
                nameControl->GetWindowTextA(name);
                m_gameManager->GetPlayer(i).m_name = name;
            }
        }
        NetLobby::g_curDlg = NULL;
    }
    UpdateButtonColours();
}

RVA(0x000c2620, 0x6)
DATA_MESSAGE_MAP(0x001ea578, 0x001ea580)
BEGIN_MESSAGE_MAP(CMultiStartDlg, CDialog)
    ON_CBN_SELCHANGE(IDC_TYPE1, CMultiStartDlg::OnSelChangeType1)
    ON_CBN_SELCHANGE(IDC_TYPE2, CMultiStartDlg::OnSelChangeType2)
    ON_CBN_SELCHANGE(IDC_TYPE3, CMultiStartDlg::OnSelChangeType3)
    ON_CBN_SELCHANGE(IDC_TYPE4, CMultiStartDlg::OnSelChangeType4)
    ON_WM_TIMER()
    ON_WM_MEASUREITEM()
    ON_WM_DRAWITEM()
    ON_BN_CLICKED(IDC_COLOR1, CMultiStartDlg::OnColor1)
    ON_BN_CLICKED(IDC_COLOR2, CMultiStartDlg::OnColor2)
    ON_BN_CLICKED(IDC_COLOR3, CMultiStartDlg::OnColor3)
    ON_BN_CLICKED(IDC_COLOR4, CMultiStartDlg::OnColor4)
    ON_BN_CLICKED(IDC_LOAD_CUSTOM, CMultiStartDlg::OnLoadCustom)
    ON_CBN_SELCHANGE(IDC_MAPLIST, CMultiStartDlg::OnSelchangeMaplist)
    ON_BN_CLICKED(IDC_NETCHAT_SEND, CMultiStartDlg::OnSend)
    ON_EN_CHANGE(IDC_NAME2, CMultiStartDlg::OnChangeName2)
    ON_EN_CHANGE(IDC_NAME1, CMultiStartDlg::OnChangeName1)
    ON_EN_CHANGE(IDC_NAME3, CMultiStartDlg::OnChangeName3)
    ON_EN_CHANGE(IDC_NAME4, CMultiStartDlg::OnChangeName4)
    ON_CBN_SELCHANGE(IDC_MAXGRUNTZ1, CMultiStartDlg::OnSelchangeMaxgruntz1)
    ON_CBN_SELCHANGE(IDC_MAXGRUNTZ2, CMultiStartDlg::OnSelchangeMaxgruntz2)
    ON_CBN_SELCHANGE(IDC_MAXGRUNTZ3, CMultiStartDlg::OnSelchangeMaxgruntz3)
    ON_CBN_SELCHANGE(IDC_MAXGRUNTZ4, CMultiStartDlg::OnSelchangeMaxgruntz4)
    ON_CBN_SELCHANGE(IDC_NETLIST, CMultiStartDlg::OnSelchangeNetlist)
    ON_BN_CLICKED(IDC_READY1, CMultiStartDlg::OnReady1)
    ON_BN_CLICKED(IDC_READY2, CMultiStartDlg::OnReady2)
    ON_BN_CLICKED(IDC_READY3, CMultiStartDlg::OnReady3)
    ON_BN_CLICKED(IDC_READY4, CMultiStartDlg::OnReady4)
    ON_BN_CLICKED(IDC_MULTIHELP, CMultiStartDlg::OnMultihelp)
    ON_CBN_SELCHANGE(IDC_MAPLIST, CMultiStartDlg::OnSelchangeMaplist)
END_MESSAGE_MAP()

RVA(0x000c2640, 0x60)
CComboBox* CMultiStartDlg::GetTypeComboBox(i32 slot) {
    CComboBox* result = NULL;
    switch (static_cast<PlayerSlot>(slot)) {
        case PLAYER_SLOT_0:
            result = static_cast<CComboBox*>(GetDlgItem(IDC_TYPE1));
            break;
        case PLAYER_SLOT_1:
            result = static_cast<CComboBox*>(GetDlgItem(IDC_TYPE2));
            break;
        case PLAYER_SLOT_2:
            result = static_cast<CComboBox*>(GetDlgItem(IDC_TYPE3));
            break;
        case PLAYER_SLOT_3:
            result = static_cast<CComboBox*>(GetDlgItem(IDC_TYPE4));
            break;
    }
    return result;
}

RVA(0x000c26c0, 0x60)
CButton* CMultiStartDlg::GetReadyCheck(i32 slot) {
    CButton* result = NULL;
    switch (static_cast<PlayerSlot>(slot)) {
        case PLAYER_SLOT_0:
            result = static_cast<CButton*>(GetDlgItem(IDC_READY1));
            break;
        case PLAYER_SLOT_1:
            result = static_cast<CButton*>(GetDlgItem(IDC_READY2));
            break;
        case PLAYER_SLOT_2:
            result = static_cast<CButton*>(GetDlgItem(IDC_READY3));
            break;
        case PLAYER_SLOT_3:
            result = static_cast<CButton*>(GetDlgItem(IDC_READY4));
            break;
    }
    return result;
}

RVA(0x000c2740, 0x60)
CEdit* CMultiStartDlg::GetNameEditCtrl(i32 slot) {
    CEdit* result = NULL;
    switch (static_cast<PlayerSlot>(slot)) {
        case PLAYER_SLOT_0:
            result = static_cast<CEdit*>(GetDlgItem(IDC_NAME1));
            break;
        case PLAYER_SLOT_1:
            result = static_cast<CEdit*>(GetDlgItem(IDC_NAME2));
            break;
        case PLAYER_SLOT_2:
            result = static_cast<CEdit*>(GetDlgItem(IDC_NAME3));
            break;
        case PLAYER_SLOT_3:
            result = static_cast<CEdit*>(GetDlgItem(IDC_NAME4));
            break;
    }
    return result;
}

RVA(0x000c27c0, 0x60)
CComboBox* CMultiStartDlg::GetMaxGruntzComboBox(i32 slot) {
    CComboBox* result = NULL;
    switch (static_cast<PlayerSlot>(slot)) {
        case PLAYER_SLOT_0:
            result = static_cast<CComboBox*>(GetDlgItem(IDC_MAXGRUNTZ1));
            break;
        case PLAYER_SLOT_1:
            result = static_cast<CComboBox*>(GetDlgItem(IDC_MAXGRUNTZ2));
            break;
        case PLAYER_SLOT_2:
            result = static_cast<CComboBox*>(GetDlgItem(IDC_MAXGRUNTZ3));
            break;
        case PLAYER_SLOT_3:
            result = static_cast<CComboBox*>(GetDlgItem(IDC_MAXGRUNTZ4));
            break;
    }
    return result;
}

RVA(0x000c2840, 0x60)
CButton* CMultiStartDlg::GetColourButton(i32 slot) {
    CButton* result = NULL;
    switch (static_cast<PlayerSlot>(slot)) {
        case PLAYER_SLOT_0:
            result = static_cast<CButton*>(GetDlgItem(IDC_COLOR1));
            break;
        case PLAYER_SLOT_1:
            result = static_cast<CButton*>(GetDlgItem(IDC_COLOR2));
            break;
        case PLAYER_SLOT_2:
            result = static_cast<CButton*>(GetDlgItem(IDC_COLOR3));
            break;
        case PLAYER_SLOT_3:
            result = static_cast<CButton*>(GetDlgItem(IDC_COLOR4));
            break;
    }
    return result;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000c28c0, 0x27)
void CMultiStartDlg::SetType(i32 slot, i32 selection) {
    CComboBox* control = GetTypeComboBox(slot);
    if (control != NULL) {
        control->SetCurSel(selection);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000c2900, 0x2a)
i32 CMultiStartDlg::GetType(i32 slot) {
    CComboBox* control = GetTypeComboBox(slot);
    if (control == NULL) {
        return CB_ERR;
    }
    return control->GetCurSel();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000c2940, 0x2b)
i32 CMultiStartDlg::GetMaxGruntz(i32 slot) {
    CComboBox* control = GetMaxGruntzComboBox(slot);
    if (control == NULL) {
        return -1;
    }
    return control->GetCurSel() + 1;
}

RVA(0x000c2980, 0x28)
void CMultiStartDlg::SetMaxGruntz(i32 slot, i32 count) {
    CComboBox* control = GetMaxGruntzComboBox(slot);
    if (control) {
        control->SetCurSel(count - 1);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000c29c0, 0x1d)
void CMultiStartDlg::SetName(i32 slot, const char* name) {
    CEdit* control = GetNameEditCtrl(slot);
    if (control != NULL) {
        control->SetWindowTextA(name);
    }
}

RVA(0x000c29f0, 0x13)
void CMultiStartDlg::OnSelChangeType1() {
    HandleTypeSelchange(0);
    BroadcastPlayerSlotChanges();
}

RVA(0x000c2a20, 0x13)
void CMultiStartDlg::OnSelChangeType2() {
    HandleTypeSelchange(1);
    BroadcastPlayerSlotChanges();
}

RVA(0x000c2a50, 0x13)
void CMultiStartDlg::OnSelChangeType3() {
    HandleTypeSelchange(2);
    BroadcastPlayerSlotChanges();
}

RVA(0x000c2a80, 0x13)
void CMultiStartDlg::OnSelChangeType4() {
    HandleTypeSelchange(3);
    BroadcastPlayerSlotChanges();
}

RVA(0x000c2ab0, 0x161)
void CMultiStartDlg::HandleTypeSelchange(i32 slot) {
    CComboBox* typeControl = GetTypeComboBox(slot);
    CEdit* nameControl = GetNameEditCtrl(slot);
    CButton* colourControl = GetColourButton(slot);
    GetMaxGruntzComboBox(slot);
    GetReadyCheck(slot);
    CPlayerSlot* player = &m_gameManager->GetPlayer(slot);
    if (typeControl->GetCurSel() == IDX(PLAYER_TYPE_NONE)) {
        if (player->IsHumanControlled() && player->IsActive()) {
            g_multi->DropLobbyPlayer(player->GetPlayerIndex());
        } else if (!player->IsHumanControlled() && player->IsActive()) {
            CPlayerSlot::SetColorAvail(IDX(player->GetColor()), true);
        }
        player->SetActive(false);
        player->SetReady(false);
        nameControl->EnableWindow(false);
        colourControl->EnableWindow(false);
    } else {
        if (typeControl->GetCurSel() != IDX(PLAYER_TYPE_HUMAN)) {
            if (player->IsHumanControlled() && player->m_active) {
                g_multi->DropLobbyPlayer(player->GetPlayerIndex());
                player->SetColor(static_cast<ColorTint>(CPlayerSlot::FindFreeColor()));
                CPlayerSlot::SetColorAvail(IDX(player->GetColor()), false);
            } else if (!player->m_active) {
                player->SetColor(static_cast<ColorTint>(CPlayerSlot::FindFreeColor()));
                CPlayerSlot::SetColorAvail(IDX(player->GetColor()), false);
            }
            player->SetReady(true);
            player->SetHumanControlled(false);
            player->SetDifficulty(
                static_cast<BattlezDifficulty>(
                    typeControl->GetCurSel() - IDX(PLAYER_TYPE_COMPUTER_EASY)
                )
            );
            player->SetActive(true);
            player->m_name = g_computerNames[slot];
        }
        nameControl->EnableWindow(true);
        colourControl->EnableWindow(true);
    }
}

RVA(0x000c2c80, 0x1a)
void CMultiStartDlg::OnTimer(u32 nIDEvent) {
    switch (nIDEvent) {
        case MULTI_START_UPDATE_TIMER:
            OnUpdate();
            break;
    }
    CDialog::OnTimer(nIDEvent);
}

RVA(0x000c2cb0, 0x1f)
BOOL CMultiStartDlg::OnInitDialog() {
    CDialog::OnInitDialog();
    SetTimer(MULTI_START_UPDATE_TIMER, 50, NULL);
    return TRUE;
}

RVA(0x000c2ce0, 0xf3)
void CMultiStartDlg::AddChatMessage(const char* message) {
    HWND edit = GetDlgItem(IDC_MULTI_CHAT_LOG)->GetSafeHwnd();
    if (!edit || !message || !message[0]) {
        return;
    }
    i32 len = ::GetWindowTextLengthA(edit);
    if (len == 0) {
        ::SendMessageA(edit, EM_SETSEL, len, -1);
    } else {
        ::SendMessageA(edit, EM_SETSEL, len, len);
    }
    char buffer[128];
    buffer[0] = '\0';
    if (len > 0) {
        strcat(buffer, "\r\n");
    }
    strcat(buffer, message);
    ::SendMessageA(edit, EM_REPLACESEL, 0, reinterpret_cast<LPARAM>(buffer));
    ::SendMessageA(edit, EM_LINESCROLL, 0, 9999);
}

RVA(0x000c2e20, 0x21d)
b32 CMultiStartDlg::UpdateButtonColours() {
    CPaintDC dc(this);
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CButton* colourControl = GetColourButton(i);
        if (colourControl == NULL) {
            continue;
        }

        CRect rect;
        colourControl->GetClientRect(&rect);
        colourControl->ClientToScreen(&rect);
        ScreenToClient(&rect);
        CBrush brush;
        if (colourControl->IsWindowEnabled()) {
            g_pGruntzMgr->GetRandomNumber();
            g_pGruntzMgr->GetRandomNumber();
            i32 shade = g_pGruntzMgr->GetRandomNumber() % 0xff;
            brush.CreateSolidBrush(RGB(shade, shade, shade));
        } else {
            brush.CreateSolidBrush(RGB(128, 128, 128));
        }
        dc.FillRect(&rect, &brush);
    }
    return true;
}

RVA(0x000c30d0, 0x12)
void CMultiStartDlg::OnMeasureItem(i32 nIDCtl, MEASUREITEMSTRUCT* lpmis) {
    CDialog::OnMeasureItem(nIDCtl, lpmis);
}

RVA(0x000c3100, 0x5c0)
void CMultiStartDlg::OnDrawItem(i32 nIDCtl, DRAWITEMSTRUCT* lpdis) {
    COLORREF color;
    b32 shouldDraw = false;
    switch (nIDCtl) {
        case IDC_COLOR1:
            if (GetColourButton(0)->IsWindowEnabled()) {
                color = TintColorRef(m_gameManager->GetPlayer(0).GetColor());
            } else {
                color = RGB(200, 200, 200);
            }
            shouldDraw = true;
            break;
        case IDC_COLOR2:
            if (GetColourButton(1)->IsWindowEnabled()) {
                color = TintColorRef(m_gameManager->GetPlayer(1).GetColor());
            } else {
                color = RGB(200, 200, 200);
            }
            shouldDraw = true;
            break;
        case IDC_COLOR3:
            if (GetColourButton(2)->IsWindowEnabled()) {
                color = TintColorRef(m_gameManager->GetPlayer(2).GetColor());
            } else {
                color = RGB(200, 200, 200);
            }
            shouldDraw = true;
            break;
        case IDC_COLOR4:
            if (GetColourButton(3)->IsWindowEnabled()) {
                color = TintColorRef(m_gameManager->GetPlayer(3).GetColor());
            } else {
                color = RGB(200, 200, 200);
            }
            shouldDraw = true;
            break;
    }
    if (shouldDraw) {
        CDC dc;
        dc.Attach(lpdis->hDC);
        CBrush brush(color);
        dc.FillRect(&lpdis->rcItem, &brush);
        dc.Detach();
    }
    CDialog::OnDrawItem(nIDCtl, lpdis);
}

RVA(0x000c3830, 0xd1)
void CMultiStartDlg::OnColor1() {
    CMulti* multi = g_multi;
    if ((!multi->IsHost() || m_gameManager->GetPlayer(0).IsHumanControlled())
        && (m_gameManager->GetPlayer(0).IsReady()
            || m_gameManager->GetPlayer(0).GetNetworkPlayerId() != multi->GetLocalPlayerId())) {
        return;
    }
    CBattlezDlgColors dlg(m_gameManager, 0, true, NULL);
    if (dlg.DoModal() == IDOK) {
        if (ChangeColor(0, IDX(dlg.m_pickedColor))) {
            BroadcastPlayerSlotChanges();
            GetDlgItem(IDC_COLOR1)->InvalidateRect(NULL, true);
        }
    }
}

RVA(0x000c3950, 0xd1)
void CMultiStartDlg::OnColor2() {
    CMulti* multi = g_multi;
    if ((!multi->IsHost() || m_gameManager->GetPlayer(1).IsHumanControlled())
        && (m_gameManager->GetPlayer(1).IsReady()
            || m_gameManager->GetPlayer(1).GetNetworkPlayerId() != multi->GetLocalPlayerId())) {
        return;
    }
    CBattlezDlgColors dlg(m_gameManager, 1, true, NULL);
    if (dlg.DoModal() == IDOK) {
        if (ChangeColor(1, IDX(dlg.m_pickedColor))) {
            BroadcastPlayerSlotChanges();
            GetDlgItem(IDC_COLOR2)->InvalidateRect(NULL, true);
        }
    }
}

RVA(0x000c3a70, 0xd1)
void CMultiStartDlg::OnColor3() {
    CMulti* multi = g_multi;
    if ((!multi->IsHost() || m_gameManager->GetPlayer(2).IsHumanControlled())
        && (m_gameManager->GetPlayer(2).IsReady()
            || m_gameManager->GetPlayer(2).GetNetworkPlayerId() != multi->GetLocalPlayerId())) {
        return;
    }
    CBattlezDlgColors dlg(m_gameManager, 2, true, NULL);
    if (dlg.DoModal() == IDOK) {
        if (ChangeColor(2, IDX(dlg.m_pickedColor))) {
            BroadcastPlayerSlotChanges();
            GetDlgItem(IDC_COLOR3)->InvalidateRect(NULL, true);
        }
    }
}

RVA(0x000c3b90, 0xd1)
void CMultiStartDlg::OnColor4() {
    CMulti* multi = g_multi;
    if ((!multi->IsHost() || m_gameManager->GetPlayer(3).IsHumanControlled())
        && (m_gameManager->GetPlayer(3).IsReady()
            || m_gameManager->GetPlayer(3).GetNetworkPlayerId() != multi->GetLocalPlayerId())) {
        return;
    }
    CBattlezDlgColors dlg(m_gameManager, 3, true, NULL);
    if (dlg.DoModal() == IDOK) {
        if (ChangeColor(3, IDX(dlg.m_pickedColor))) {
            BroadcastPlayerSlotChanges();
            GetDlgItem(IDC_COLOR4)->InvalidateRect(NULL, true);
        }
    }
}

RVA(0x000c3cb0, 0x128)
void CMultiStartDlg::OnLoadCustom() {
    if (!g_multi->IsHost()) {
        return;
    }
    CBattlezDlgCustom dlg(NULL);
    if (dlg.DoModal() == IDOK && !dlg.m_customName.IsEmpty()) {
        CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MAPLIST));
        CWnd* mapEdit = mapList->GetWindow(GW_CHILD);
        if (mapEdit == NULL) {
            return;
        }
        dlg.m_customName.MakeLower();
        mapEdit->SetWindowTextA(dlg.m_customName);
        m_usesCustomMap = true;
        g_multi->m_usesCustomLevel = true;
        g_multi->m_customLevelName = static_cast<LPCTSTR>(dlg.m_customName);
        g_multi->m_builtInLevelName = "";
        g_multi->SendGameSettings(NULL);
    }
}

RVA(0x000c3e30, 0xfe)
void CMultiStartDlg::OnSelchangeMaplist() {
    if (g_multi->IsHost()) {
        CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MAPLIST));
        if (mapList != NULL) {
            i32 selection = mapList->GetCurSel();
            if (selection != CB_ERR) {
                CString mapName;
                mapList->GetLBText(selection, mapName);
                if (!mapName.IsEmpty()) {
                    m_usesCustomMap = false;
                }
                g_multi->m_usesCustomLevel = false;
                g_multi->m_customLevelName = "";
                g_multi->m_builtInLevelName = static_cast<LPCTSTR>(mapName);
                g_multi->SendGameSettings(NULL);
            }
        }
    }
}

RVA(0x000c3f70, 0xfb)
void CMultiStartDlg::OnSend() {
    CWnd* input = GetDlgItem(IDC_MULTI_CHAT_INPUT);
    if (input == NULL) {
        return;
    }
    CString message, inputText;
    GetNameEditCtrl(GetLocalSlot())->GetWindowTextA(message);
    message += " says: ";
    input->GetWindowTextA(inputText);
    if (!inputText.IsEmpty()) {
        message += inputText;
        AddChatMessage(message);
        input->SetWindowTextA("");
        // Broadcast truncation writes into the CString buffer without updating its length;
        // this local is destroyed immediately afterward.
        g_multi->SendChatMessage(
            const_cast<char*>(static_cast<const char*>(message)),
            false,
            false,
            NULL
        );
    }
}

RVA(0x000c40b0, 0x42)
void CMultiStartDlg::BroadcastPlayerSlotChanges() {
    CMulti* multi = g_multi;
    if (multi->IsHost()) {
        multi->SendPlayerTable(NULL);
        UpdatePlayers(true);
    } else {
        g_multi->SendPlayerUpdate(m_gameManager->FindPlayerByNetworkId(multi->GetLocalPlayerId()));
    }
}

RVA(0x000c4120, 0xc2)
b32 CMultiStartDlg::UpdateGameSettings() {
    CWnd* control = GetDlgItem(IDCANCEL);
    control->EnableWindow(true);
    control = GetDlgItem(IDX(IDC_NETCHAT_SEND));
    control->EnableWindow(true);
    control = GetDlgItem(IDC_MULTI_CHAT_INPUT);
    control->EnableWindow(true);
    control = GetDlgItem(IDC_MULTI_CHAT_LOG);
    control->EnableWindow(true);
    CString mapName;
    if (!g_multi->UsesCustomLevel()) {
        CString builtInName;
    }
    return true;
}

RVA(0x000c4230, 0x38e)
b32 CMultiStartDlg::UpdatePlayers(b32 force) {
    GetFocus();
    b32 allLivePlayersReady = true;
    b32 hasRemoteHumanPlayer = false;
    i32 localSlot = GetLocalSlot();
    b32 localReadyFlag = g_multi->IsHost() ? m_gameManager->GetPlayer(localSlot).IsReady() : true;
    for (i32 slot = 0; slot < PLAYER_SLOT_COUNT; slot++) {
        CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(slot);
        if (player) {
            if (player->GetNetworkPlayerId() != g_multi->GetLocalPlayerId()
                && player->IsHumanControlled() && player->IsActive()) {
                hasRemoteHumanPlayer = true;
            }
            CEdit* nameControl = GetNameEditCtrl(slot);
            if ((g_multi->IsHost() && !player->IsHumanControlled())
                || player->GetNetworkPlayerId() == g_multi->GetLocalPlayerId()) {
                nameControl->EnableWindow(true);
            } else {
                nameControl->EnableWindow(false);
            }
            CComboBox* typeControl = GetTypeComboBox(slot);
            if (g_multi->IsHost() && !localReadyFlag
                && player->GetNetworkPlayerId() != g_multi->GetLocalPlayerId()) {
                typeControl->EnableWindow(true);
            } else {
                typeControl->EnableWindow(false);
            }
            CButton* readyControl = GetReadyCheck(slot);
            if (player->GetNetworkPlayerId() == g_multi->GetLocalPlayerId()) {
                readyControl->EnableWindow(true);
            } else {
                readyControl->EnableWindow(false);
            }
            if (!player->IsReady() && player->IsActive()) {
                readyControl->SetCheck(BST_UNCHECKED);
                allLivePlayersReady = false;
            } else if (player->IsActive()) {
                readyControl->SetCheck(BST_CHECKED);
            } else {
                readyControl->SetCheck(BST_UNCHECKED);
            }
            CComboBox* maxGruntzControl = GetMaxGruntzComboBox(slot);
            maxGruntzControl->EnableWindow(
                g_multi->IsHost() && player->IsActive() && !localReadyFlag
            );
            SetMaxGruntz(slot, player->IsActive() ? player->GetMaxGruntz() : 0);
            if (!force) {
                if (GetLocalSlot() == slot) {
                    continue;
                }
                if (g_multi->IsHost() && !player->IsHumanControlled()) {
                    continue;
                }
            }
            if (player->IsActive()) {
                GetNameEditCtrl(slot)->SetWindowTextA(player->GetName());
                if (player->IsHumanControlled()) {
                    CComboBox* typeCombo = GetTypeComboBox(slot);
                    typeCombo->SetCurSel(IDX(PLAYER_TYPE_HUMAN));
                } else {
                    i32 difficulty = IDX(player->GetDifficulty());
                    CComboBox* typeCombo = GetTypeComboBox(slot);
                    typeCombo->SetCurSel(difficulty + IDX(PLAYER_TYPE_COMPUTER_EASY));
                }
                HandleTypeSelchange(slot);
            } else {
                GetNameEditCtrl(slot)->SetWindowTextA("");
                CComboBox* typeCombo = GetTypeComboBox(slot);
                typeCombo->SetCurSel(IDX(PLAYER_TYPE_NONE));
                HandleTypeSelchange(slot);
            }
        }
    }
    if (g_multi->IsHost()) {
        CWnd* ok = GetDlgItem(IDOK);
        if (ok == NULL) {
            return false;
        }
        ok->EnableWindow(hasRemoteHumanPlayer & allLivePlayersReady);
    }
    GetDlgItem(IDC_COLOR1)->Invalidate();
    GetDlgItem(IDC_COLOR2)->Invalidate();
    GetDlgItem(IDC_COLOR3)->Invalidate();
    GetDlgItem(IDC_COLOR4)->Invalidate();
    return true;
}

RVA(0x000c46b0, 0x384)
void CMultiStartDlg::OnUpdate() {
    if (g_updateBusy) {
        return;
    }
    g_updateBusy = true;
    CSession* session = g_multi->GetNetMgr()->GetSelectedSession();
    if (session == NULL) {
        // Retail bug: g_updateBusy stays set on this way out, and neither this window nor the next
        // one is ever brought up to date again.
        return;
    }
    g_multi->GetNetMgr()->EnumPlayers(session, DPENUMPLAYERS_ALL);
    g_multi->UpdateLocalPlayer();
    if (g_netStatsTick == 0) {
        g_multi->SendDataToOthers(NETMSG_LATENCY_PROBE, timeGetTime(), 0);
    }
    if (!g_multi->IsHost()) {
        if (g_netStatsTick == 0) {
            g_multi->ReportMaxAckLatency();
        }
        EnableWindow(false);
        b32 verified = g_multi->VerifyCustomLevel(session, g_multi->GetLocalPlayer());
        EnableWindow(true);
        if (verified) {
            EndDialog(IDOK);
            g_updateBusy = false;
            return;
        }
    } else {
        g_multi->ReceiveMessages();
        if (g_multi->IsDynCmdDelay()) {
            g_multi->CalcGameSettings();
        }
    }
    if (++g_netStatsTick > 3) {
        g_netStatsTick = 0;
    }
    if (g_latencyDisplayTick == 0) {
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(i);
            CWnd* latencyValueControl;
            CWnd* latencyUnitControl;
            switch (static_cast<PlayerSlot>(i)) {
                case PLAYER_SLOT_0:
                    latencyValueControl = GetDlgItem(IDC_PLAYER_LATENCY_VALUE0);
                    latencyUnitControl = GetDlgItem(IDC_PLAYER_LATENCY_UNIT0);
                    break;
                case PLAYER_SLOT_1:
                    latencyValueControl = GetDlgItem(IDC_PLAYER_LATENCY_VALUE1);
                    latencyUnitControl = GetDlgItem(IDC_PLAYER_LATENCY_UNIT1);
                    break;
                case PLAYER_SLOT_2:
                    latencyValueControl = GetDlgItem(IDC_PLAYER_LATENCY_VALUE2);
                    latencyUnitControl = GetDlgItem(IDC_PLAYER_LATENCY_UNIT2);
                    break;
                case PLAYER_SLOT_3:
                    latencyValueControl = GetDlgItem(IDC_PLAYER_LATENCY_VALUE3);
                    latencyUnitControl = GetDlgItem(IDC_PLAYER_LATENCY_UNIT3);
                    break;
            }
            if (player->IsActive() && player->IsHumanControlled()) {
                char latencyText[32];
                wsprintfA(latencyText, "%d", player->m_latency.m_averageRoundTripMs);
                latencyValueControl->SetWindowTextA(latencyText);
                latencyUnitControl->SetWindowTextA("ms");
            } else {
                latencyValueControl->SetWindowTextA("");
                latencyUnitControl->SetWindowTextA("");
            }
        }
    }
    if (++g_latencyDisplayTick > 49) {
        g_latencyDisplayTick = 0;
    }
    if (g_multi->IsSessionTerminated()) {
        KillTimer(MULTI_START_UPDATE_TIMER);
        // Retail bug: the window stays open behind this message although its timer has stopped.
        // The other endings below close it.
        g_multi->DisplayError("The game session has been terminated.", 0);
        g_updateBusy = false;
        return;
    }
    if (g_multi->IsColorSelectionRejected()) {
        g_multi->SetColorSelectionRejected(false);
        g_multi->DisplayError("Someone has already selected that color.", 0);
        g_updateBusy = false;
        return;
    }
    if (g_multi->IsRemovedByHost()) {
        KillTimer(MULTI_START_UPDATE_TIMER);
        g_multi->DisplayError("You have been removed from the game by the host.", 0);
    } else if (g_multi->IsGameClosed()) {
        KillTimer(MULTI_START_UPDATE_TIMER);
        g_multi->DisplayError("This game is closed.", 0);
    } else if (g_multi->IsGameFull()) {
        KillTimer(MULTI_START_UPDATE_TIMER);
        g_multi->DisplayError("This game is already full.", 0);
    } else if (g_multi->IsVersionMismatch()) {
        KillTimer(MULTI_START_UPDATE_TIMER);
        g_multi->DisplayError(
            "This version is not the same as the host computer's version of the game.",
            0
        );
    } else {
        if (g_playerRosterChanged) {
            UpdatePlayers(true);
            UpdateGameSettings();
            UpdateMapControls();
            UpdateNetControls();
            g_playerRosterChanged = false;
        }
        if (g_multi->AreGameSettingsUpdated()) {
            UpdateGameSettings();
            UpdateMapControls();
            UpdateNetControls();
            g_multi->m_gameSettingsUpdated = false;
        }
        g_updateBusy = false;
        return;
    }
    EndDialog(0);
    g_updateBusy = false;
}

RVA(0x000c4b30, 0x1f)
i32 CMultiStartDlg::GetLocalSlot() {
    CPlayerSlot* player = m_gameManager->FindPlayerByNetworkId(g_multi->GetLocalPlayerId());
    if (player == NULL) {
        return IDX(PLAYER_SLOT_NONE);
    }
    return player->GetPlayerIndex();
}

RVA(0x000c4b60, 0x77)
b32 CMultiStartDlg::ChangeColor(i32 slot, i32 color) {
    CPlayerSlot* player = &m_gameManager->GetPlayer(slot);
    ColorTint tint = static_cast<ColorTint>(color);
    if (g_multi->IsHost()) {
        if (!CPlayerSlot::IsColorAvail(IDX(tint))) {
            g_multi->DisplayError("Someone has already selected that color.", 0);
            return false;
        }
        CPlayerSlot::SetColorAvail(IDX(player->GetColor()), true);
        CPlayerSlot::SetColorAvail(IDX(tint), false);
    }
    player->SetColor(tint);
    return true;
}

RVA(0x000c4c00, 0x190)
void CMultiStartDlg::OnOK() {
    if (!g_multi->IsHost()) {
        return;
    }
    // Retail bug: the addresses of the two functions are tested and not their results, so a game
    // without delays is never held back.
    if (&CMulti::GetCmdDelay == NULL) {
        return;
    }
    if (&CMulti::GetResendDelay == NULL) {
        return;
    }
    g_multi->SendToOthers(NETMSG_VERIFY_CUSTOM_LEVEL, DPSEND_GUARANTEED);
    b32 usesCustomLevel = g_multi->UsesCustomLevel();
    i32 levelChecksum = g_pGruntzMgr->GetLevelCRC(
        false,
        false,
        usesCustomLevel,
        0,
        usesCustomLevel ? g_multi->GetCustomLevelName() : g_multi->GetLevelName()
    );
    g_multi->m_levelChecksumsMatch = false;
    if (!g_multi->ExchangeLevelChecksums(levelChecksum)) {
        g_multi->m_customLevelVerificationPending = false;
        EnableWindow(false);
        g_pGruntzMgr->DisplayMessage(
            "Unable to verify custom level with other players. The game will not start."
        );
        EnableWindow(true);
    } else if (g_multi->DoLevelChecksumsMatch()) {
        g_multi->m_customLevelVerificationPending = true;
        CDialog::OnOK();
    } else {
        g_multi->m_customLevelVerificationPending = false;
        EnableWindow(false);
        g_pGruntzMgr->DisplayMessage("Not all players have the (same) custom level.");
        EnableWindow(true);
    }
}

RVA(0x000c4e40, 0x8)
void CMultiStartDlg::OnChangeName1() {
    HandleNameChange(0);
}

RVA(0x000c4e60, 0x8)
void CMultiStartDlg::OnChangeName2() {
    HandleNameChange(1);
}

RVA(0x000c4e80, 0x8)
void CMultiStartDlg::OnChangeName3() {
    HandleNameChange(2);
}

RVA(0x000c4ea0, 0x8)
void CMultiStartDlg::OnChangeName4() {
    HandleNameChange(3);
}

RVA(0x000c4ec0, 0x3)
void CMultiStartDlg::HandleNameChange(i32 slot) {}

RVA(0x000c4ee0, 0x33)
void CMultiStartDlg::OnSelchangeMaxgruntz1() {
    CComboBox* combo = GetMaxGruntzComboBox(0);
    g_pGruntzMgr->GetPlayer(0).SetMaxGruntz(combo->GetCurSel() + 1);
    BroadcastPlayerSlotChanges();
}

RVA(0x000c4f30, 0x33)
void CMultiStartDlg::OnSelchangeMaxgruntz2() {
    CComboBox* combo = GetMaxGruntzComboBox(1);
    g_pGruntzMgr->GetPlayer(1).SetMaxGruntz(combo->GetCurSel() + 1);
    BroadcastPlayerSlotChanges();
}

RVA(0x000c4f80, 0x33)
void CMultiStartDlg::OnSelchangeMaxgruntz3() {
    CComboBox* combo = GetMaxGruntzComboBox(2);
    g_pGruntzMgr->GetPlayer(2).SetMaxGruntz(combo->GetCurSel() + 1);
    BroadcastPlayerSlotChanges();
}

RVA(0x000c4fd0, 0x33)
void CMultiStartDlg::OnSelchangeMaxgruntz4() {
    CComboBox* combo = GetMaxGruntzComboBox(3);
    g_pGruntzMgr->GetPlayer(3).SetMaxGruntz(combo->GetCurSel() + 1);
    BroadcastPlayerSlotChanges();
}

RVA(0x000c5020, 0x95)
void CMultiStartDlg::OnSelchangeNetlist() {
    if (!g_multi->IsHost()) {
        return;
    }
    i32 cmdDelay, resendDelay;
    HWND dialogHwnd = GetSafeHwnd();
    m_latencyList->GetSelItemData(dialogHwnd, IDC_NETLIST, &cmdDelay, &resendDelay);
    if (cmdDelay != 0 || resendDelay != 0) {
        g_multi->m_cmdDelay = cmdDelay;
        g_multi->m_resendDelay = resendDelay;
        g_multi->m_dynCmdDelay = false;
        g_multi->SendGameSettings(NULL);
    } else {
        g_multi->m_dynCmdDelay = true;
    }
}

RVA(0x000c50f0, 0x9b)
void CMultiStartDlg::HandleChangeReady(i32 slot) {
    CButton* readyCheck = GetReadyCheck(slot);
    if (!readyCheck) {
        return;
    }
    b32 checked = readyCheck->GetCheck();
    CPlayerSlot* player = &g_pGruntzMgr->GetPlayer(slot);
    if (!player) {
        return;
    }
    if (checked) {
        player->SetReady(true);
    } else {
        player->SetReady(false);
    }
    if (g_multi->IsHost()) {
        g_multi->SendPlayerTable(NULL);
        UpdatePlayers(true);
        UpdateGameSettings();
        UpdateMapControls();
        UpdateNetControls();
    } else {
        g_multi->SendPlayerUpdate(player);
    }
}

RVA(0x000c51c0, 0x8)
void CMultiStartDlg::OnReady1() {
    HandleChangeReady(0);
}

RVA(0x000c51e0, 0x8)
void CMultiStartDlg::OnReady2() {
    HandleChangeReady(1);
}

RVA(0x000c5200, 0x8)
void CMultiStartDlg::OnReady3() {
    HandleChangeReady(2);
}

RVA(0x000c5220, 0x8)
void CMultiStartDlg::OnReady4() {
    HandleChangeReady(3);
}

RVA(0x000c5240, 0x2c)
BOOL CMultiStartDlg::DestroyWindow() {
    if (m_latencyList) {
        delete m_latencyList;
        m_latencyList = NULL;
    }
    return CDialog::DestroyWindow();
}

RVA(0x000c52f0, 0x43)
void CMultiStartDlg::OnMultihelp() {
    char message[128];
    wsprintfA(
        message,
        "Using CmdDelay of %d and ResendDelay of %d.",
        g_multi->GetCmdDelay(),
        g_multi->GetResendDelay()
    );
    AddChatMessage(message);
}
