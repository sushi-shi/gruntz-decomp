#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/MultiStartDlg.h>

#include <Enums.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/ColorTintRef.h>
#include <Gruntz/CustomMapSelection.h>
#include <Gruntz/Dialogs.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCmdMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzPlayer.h>
#include <Gruntz/LatencyList.h>
#include <Gruntz/Multi.h>
#include <Gruntz/MultiStartDlgCtrlId.h>
#include <Gruntz/NetLobbyCtrlId.h>
#include <Ints.h>
#include <NetMgr/NetMgr.h>
#include <NetMgr/NetProviderNode.h>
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
CMulti* g_multiState;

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
    g_multiState = static_cast<CMulti*>(g_gameReg->GetCurrentState());
}

RVA_COMPGEN(0x000c1810, 0x1e, ??_GCMultiStartDlg@@UAEPAXI@Z)

RVA(0x000c1840, 0x16e)
b32 CMultiStartDlg::InitMapControls() {
    CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MULTI_WORLD));
    if (mapList == NULL) {
        return false;
    }
    CRezDir* maps = m_gameManager->m_resourceArchive->GetDirFromPath("GAME_MULTI");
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
    CEdit* mapEdit = static_cast<CEdit*>(GetDlgItem(IDC_MULTI_WORLD)->GetWindow(GW_CHILD));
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

// @early-stop
RVA(0x000c1aa0, 0x2f8)
b32 CMultiStartDlg::UpdateMapControls() {
    if (g_multiState->m_isHost) {
        CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MULTI_WORLD));
        CWnd* mapEdit = GetDlgItem(IDC_MULTI_WORLD)->GetWindow(GW_CHILD);
        CWnd* customButton = GetDlgItem(IDC_MULTI_CUSTOM_WORLD);
        CWnd* helpButton = GetDlgItem(IDC_MULTI_ECHO_LATENCY);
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
        b32 canEditMap = !m_gameManager->GetPlayer(localSlot).m_ready;
        mapList->EnableWindow(canEditMap);
        customButton->EnableWindow(canEditMap);
        helpButton->EnableWindow(false);
        return true;
    }
    CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MULTI_WORLD));
    CWnd* mapEdit = GetDlgItem(IDC_MULTI_WORLD)->GetWindow(GW_CHILD);
    CWnd* customButton = GetDlgItem(IDC_MULTI_CUSTOM_WORLD);
    CWnd* helpButton = GetDlgItem(IDC_MULTI_ECHO_LATENCY);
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
    m_usesCustomMap = g_multiState->m_usesCustomLevel;
    if (m_usesCustomMap) {
        mapEdit->SetWindowTextA(g_multiState->CustomLevelName());
    } else {
        CString currentName;
        mapEdit->GetWindowTextA(currentName);
        if (currentName.Compare(g_multiState->BuiltInLevelName())) {
            mapEdit->SetWindowTextA(g_multiState->BuiltInLevelName());
        }
    }
    mapList->EnableWindow(false);
    customButton->EnableWindow(false);
    helpButton->EnableWindow(false);
    return true;
}

RVA(0x000c1e60, 0x115)
b32 CMultiStartDlg::InitNetControls() {
    m_latencyList = new CLatencyList;
    CMulti* multi = g_multiState;
    NetConnectionType connectionType = NETCONN_GENERIC;
    CNetProviderNode* provider = multi->m_netMgr->m_selectedProvider;
    if (multi->m_lobbyLaunch) {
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
    m_latencyList->PopulateOptions(connectionType);
    HWND dialogHwnd = GetSafeHwnd();
    m_latencyList->FillCombo(dialogHwnd, IDC_MULTI_LATENCY);
    m_latencyList->SelectItem(dialogHwnd, IDC_MULTI_LATENCY, 0, 0);
    g_multiState->m_autoCommandDelay = true;
    return true;
}

RVA(0x000c1fd0, 0x99)
b32 CMultiStartDlg::UpdateNetControls() {
    CWnd* netList = GetDlgItem(IDC_MULTI_LATENCY);
    if (netList == NULL) {
        return false;
    }
    CMulti* multi = g_multiState;
    if (multi->m_isHost) {
        i32 localSlot = GetLocalSlot();
        netList->EnableWindow(!m_gameManager->GetPlayer(localSlot).m_ready);
    } else {
        netList->EnableWindow(false);
    }
    HWND dialogHwnd = GetSafeHwnd();
    if (g_multiState->m_autoCommandDelay) {
        m_latencyList->SelectItem(dialogHwnd, IDC_MULTI_LATENCY, 0, 0);
    } else {
        m_latencyList->SelectItem(
            dialogHwnd,
            IDC_MULTI_LATENCY,
            g_multiState->m_commandDelay,
            g_multiState->m_resendInterval
        );
    }
    return true;
}

RVA(0x000c20a0, 0x45a)
void CMultiStartDlg::DoDataExchange(CDataExchange* pDX) {
    CRegMgr* reg = static_cast<CRegMgr*>(g_gameReg->m_settings);
    if (!pDX->m_bSaveAndValidate) {
        GetDlgItem(IDC_MULTI_GAME_NAME)->SetWindowTextA(g_multiState->GameName());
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
        if (g_multiState->m_isHost && customFlag != CUSTOM_MAP_UNINITIALIZED) {
            char mapName[256];
            DWORD size = sizeof(mapName);
            reg->Get("LastMultiMap", mapName, size, "");
            m_usesCustomMap = customFlag;
            if (customFlag != CUSTOM_MAP_STANDARD) {
                char path[256];
                sprintf(path, "custom\\%s", mapName);
                FILE* file = fopen(path, "rb");
                if (file != NULL) {
                    CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MULTI_WORLD));
                    CWnd* mapEdit = mapList->GetWindow(GW_CHILD);
                    if (mapEdit == NULL) {
                        return;
                    }
                    mapEdit->SetWindowTextA(mapName);
                    g_multiState->m_usesCustomLevel = true;
                    g_multiState->m_customLevelName = mapName;
                    g_multiState->m_builtInLevelName = "";
                    fclose(file);
                }
            } else {
                CWnd* mapEdit = GetDlgItem(IDC_MULTI_WORLD)->GetWindow(GW_CHILD);
                if (mapEdit == NULL) {
                    return;
                }
                mapEdit->SetWindowTextA(mapName);
                g_multiState->m_usesCustomLevel = false;
                g_multiState->m_customLevelName = "";
                g_multiState->m_builtInLevelName = mapName;
            }
        }
        g_netMessageEditHwnd = GetDlgItem(IDC_MULTI_CHAT_LOG)->GetSafeHwnd();
        g_multiState->m_netMgr->m_selectedPlayer = NULL;
        g_multiState->PollSession();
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
        CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MULTI_WORLD));
        CWnd* mapEdit = mapList->GetWindow(GW_CHILD);
        if (mapEdit == NULL) {
            return;
        }
        mapEdit->GetWindowTextA(m_mapName);
        if (g_multiState->m_isHost) {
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
    ON_CBN_SELCHANGE(CTRL_PLAYER_TYPE0, CMultiStartDlg::OnSelChangeType1)
    ON_CBN_SELCHANGE(CTRL_PLAYER_TYPE1, CMultiStartDlg::OnSelChangeType2)
    ON_CBN_SELCHANGE(CTRL_PLAYER_TYPE2, CMultiStartDlg::OnSelChangeType3)
    ON_CBN_SELCHANGE(CTRL_PLAYER_TYPE3, CMultiStartDlg::OnSelChangeType4)
    ON_WM_TIMER()
    ON_WM_MEASUREITEM()
    ON_WM_DRAWITEM()
    ON_BN_CLICKED(CTRL_PLAYER_COLOR0, CMultiStartDlg::OnColor1)
    ON_BN_CLICKED(CTRL_PLAYER_COLOR1, CMultiStartDlg::OnColor2)
    ON_BN_CLICKED(CTRL_PLAYER_COLOR2, CMultiStartDlg::OnColor3)
    ON_BN_CLICKED(CTRL_PLAYER_COLOR3, CMultiStartDlg::OnColor4)
    ON_BN_CLICKED(IDC_MULTI_CUSTOM_WORLD, CMultiStartDlg::OnLoadCustom)
    ON_CBN_SELCHANGE(IDC_MULTI_WORLD, CMultiStartDlg::OnSelchangeMaplist)
    ON_BN_CLICKED(IDC_NETCHAT_SEND, CMultiStartDlg::OnSend)
    ON_EN_CHANGE(CTRL_PLAYER_NAME1, CMultiStartDlg::OnChangeName2)
    ON_EN_CHANGE(CTRL_PLAYER_NAME0, CMultiStartDlg::OnChangeName1)
    ON_EN_CHANGE(CTRL_PLAYER_NAME2, CMultiStartDlg::OnChangeName3)
    ON_EN_CHANGE(CTRL_PLAYER_NAME3, CMultiStartDlg::OnChangeName4)
    ON_CBN_SELCHANGE(CTRL_PLAYER_MAX_GRUNTZ0, CMultiStartDlg::OnSelchangeMaxgruntz1)
    ON_CBN_SELCHANGE(CTRL_PLAYER_MAX_GRUNTZ1, CMultiStartDlg::OnSelchangeMaxgruntz2)
    ON_CBN_SELCHANGE(CTRL_PLAYER_MAX_GRUNTZ2, CMultiStartDlg::OnSelchangeMaxgruntz3)
    ON_CBN_SELCHANGE(CTRL_PLAYER_MAX_GRUNTZ3, CMultiStartDlg::OnSelchangeMaxgruntz4)
    ON_CBN_SELCHANGE(IDC_MULTI_LATENCY, CMultiStartDlg::OnSelchangeNetlist)
    ON_BN_CLICKED(CTRL_PLAYER_READY0, CMultiStartDlg::OnReady1)
    ON_BN_CLICKED(CTRL_PLAYER_READY1, CMultiStartDlg::OnReady2)
    ON_BN_CLICKED(CTRL_PLAYER_READY2, CMultiStartDlg::OnReady3)
    ON_BN_CLICKED(CTRL_PLAYER_READY3, CMultiStartDlg::OnReady4)
    ON_BN_CLICKED(IDC_MULTI_ECHO_LATENCY, CMultiStartDlg::OnMultihelp)
    ON_CBN_SELCHANGE(IDC_MULTI_WORLD, CMultiStartDlg::OnSelchangeMaplist)
END_MESSAGE_MAP()

RVA(0x000c2640, 0x60)
CComboBox* CMultiStartDlg::GetTypeComboBox(i32 slot) {
    CComboBox* result = NULL;
    switch (static_cast<PlayerSlot>(slot)) {
        case PLAYER_SLOT_0:
            result = static_cast<CComboBox*>(GetDlgItem(CTRL_PLAYER_TYPE0));
            break;
        case PLAYER_SLOT_1:
            result = static_cast<CComboBox*>(GetDlgItem(CTRL_PLAYER_TYPE1));
            break;
        case PLAYER_SLOT_2:
            result = static_cast<CComboBox*>(GetDlgItem(CTRL_PLAYER_TYPE2));
            break;
        case PLAYER_SLOT_3:
            result = static_cast<CComboBox*>(GetDlgItem(CTRL_PLAYER_TYPE3));
            break;
    }
    return result;
}

RVA(0x000c26c0, 0x60)
CButton* CMultiStartDlg::GetReadyCheck(i32 slot) {
    CButton* result = NULL;
    switch (static_cast<PlayerSlot>(slot)) {
        case PLAYER_SLOT_0:
            result = static_cast<CButton*>(GetDlgItem(CTRL_PLAYER_READY0));
            break;
        case PLAYER_SLOT_1:
            result = static_cast<CButton*>(GetDlgItem(CTRL_PLAYER_READY1));
            break;
        case PLAYER_SLOT_2:
            result = static_cast<CButton*>(GetDlgItem(CTRL_PLAYER_READY2));
            break;
        case PLAYER_SLOT_3:
            result = static_cast<CButton*>(GetDlgItem(CTRL_PLAYER_READY3));
            break;
    }
    return result;
}

RVA(0x000c2740, 0x60)
CEdit* CMultiStartDlg::GetNameEditCtrl(i32 slot) {
    CEdit* result = NULL;
    switch (static_cast<PlayerSlot>(slot)) {
        case PLAYER_SLOT_0:
            result = static_cast<CEdit*>(GetDlgItem(CTRL_PLAYER_NAME0));
            break;
        case PLAYER_SLOT_1:
            result = static_cast<CEdit*>(GetDlgItem(CTRL_PLAYER_NAME1));
            break;
        case PLAYER_SLOT_2:
            result = static_cast<CEdit*>(GetDlgItem(CTRL_PLAYER_NAME2));
            break;
        case PLAYER_SLOT_3:
            result = static_cast<CEdit*>(GetDlgItem(CTRL_PLAYER_NAME3));
            break;
    }
    return result;
}

RVA(0x000c27c0, 0x60)
CComboBox* CMultiStartDlg::GetMaxGruntzComboBox(i32 slot) {
    CComboBox* result = NULL;
    switch (static_cast<PlayerSlot>(slot)) {
        case PLAYER_SLOT_0:
            result = static_cast<CComboBox*>(GetDlgItem(CTRL_PLAYER_MAX_GRUNTZ0));
            break;
        case PLAYER_SLOT_1:
            result = static_cast<CComboBox*>(GetDlgItem(CTRL_PLAYER_MAX_GRUNTZ1));
            break;
        case PLAYER_SLOT_2:
            result = static_cast<CComboBox*>(GetDlgItem(CTRL_PLAYER_MAX_GRUNTZ2));
            break;
        case PLAYER_SLOT_3:
            result = static_cast<CComboBox*>(GetDlgItem(CTRL_PLAYER_MAX_GRUNTZ3));
            break;
    }
    return result;
}

RVA(0x000c2840, 0x60)
CButton* CMultiStartDlg::GetColourButton(i32 slot) {
    CButton* result = NULL;
    switch (static_cast<PlayerSlot>(slot)) {
        case PLAYER_SLOT_0:
            result = static_cast<CButton*>(GetDlgItem(CTRL_PLAYER_COLOR0));
            break;
        case PLAYER_SLOT_1:
            result = static_cast<CButton*>(GetDlgItem(CTRL_PLAYER_COLOR1));
            break;
        case PLAYER_SLOT_2:
            result = static_cast<CButton*>(GetDlgItem(CTRL_PLAYER_COLOR2));
            break;
        case PLAYER_SLOT_3:
            result = static_cast<CButton*>(GetDlgItem(CTRL_PLAYER_COLOR3));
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
        return -1;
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

// @early-stop
RVA(0x000c2ab0, 0x161)
void CMultiStartDlg::HandleTypeSelchange(i32 slot) {
    CComboBox* typeControl = GetTypeComboBox(slot);
    CEdit* nameControl = GetNameEditCtrl(slot);
    CButton* colourControl = GetColourButton(slot);
    GetMaxGruntzComboBox(slot);
    GetReadyCheck(slot);
    GruntzPlayer* player = &m_gameManager->GetPlayer(slot);
    if (typeControl->GetCurSel() == IDX(MULTI_PLAYER_SLOT_CLOSED)) {
        if (player->IsHumanControlled() && player->IsActive()) {
            g_multiState->DropLobbyPlayer(player->GetPlayerIndex());
        } else if (!player->IsHumanControlled() && player->IsActive()) {
            SetPlayerColorAvailable(player->GetColor(), true);
        }
        player->m_active = false;
        player->m_ready = false;
        nameControl->EnableWindow(false);
        colourControl->EnableWindow(false);
    } else {
        if (typeControl->GetCurSel() != IDX(MULTI_PLAYER_HUMAN)) {
            if (player->IsHumanControlled()) {
                if (player->IsActive()) {
                    g_multiState->DropLobbyPlayer(player->GetPlayerIndex());
                }
                player->m_color = FindAvailablePlayerColor();
                SetPlayerColorAvailable(player->GetColor(), false);
            } else if (!player->IsActive()) {
                player->m_color = FindAvailablePlayerColor();
                SetPlayerColorAvailable(player->GetColor(), false);
            }
            player->m_ready = true;
            player->SetHumanControlled(false);
            player->m_difficulty = static_cast<BattlezDifficulty>(
                typeControl->GetCurSel() - IDX(MULTI_PLAYER_COMPUTER_EASY)
            );
            player->m_active = true;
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
            GetRandomNumber();
            GetRandomNumber();
            i32 shade = GetRandomNumber() % 0xff;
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
        case CTRL_PLAYER_COLOR0:
            if (GetColourButton(0)->IsWindowEnabled()) {
                color = TintColorRef(m_gameManager->GetPlayer(0).GetColor());
            } else {
                color = RGB(200, 200, 200);
            }
            shouldDraw = true;
            break;
        case CTRL_PLAYER_COLOR1:
            if (GetColourButton(1)->IsWindowEnabled()) {
                color = TintColorRef(m_gameManager->GetPlayer(1).GetColor());
            } else {
                color = RGB(200, 200, 200);
            }
            shouldDraw = true;
            break;
        case CTRL_PLAYER_COLOR2:
            if (GetColourButton(2)->IsWindowEnabled()) {
                color = TintColorRef(m_gameManager->GetPlayer(2).GetColor());
            } else {
                color = RGB(200, 200, 200);
            }
            shouldDraw = true;
            break;
        case CTRL_PLAYER_COLOR3:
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
    CMulti* multi = g_multiState;
    if ((!multi->m_isHost || m_gameManager->GetPlayer(0).IsHumanControlled())
        && (m_gameManager->GetPlayer(0).m_ready
            || m_gameManager->GetPlayer(0).GetNetworkPlayerId() != multi->m_localPlayerId)) {
        return;
    }
    CBattlezDlgColors dlg(m_gameManager, 0, true, NULL);
    if (dlg.DoModal() == IDOK) {
        if (ChangeColor(0, IDX(dlg.m_pickedColor))) {
            BroadcastPlayerSlotChanges();
            GetDlgItem(CTRL_PLAYER_COLOR0)->InvalidateRect(NULL, true);
        }
    }
}

RVA(0x000c3950, 0xd1)
void CMultiStartDlg::OnColor2() {
    CMulti* multi = g_multiState;
    if ((!multi->m_isHost || m_gameManager->GetPlayer(1).IsHumanControlled())
        && (m_gameManager->GetPlayer(1).m_ready
            || m_gameManager->GetPlayer(1).GetNetworkPlayerId() != multi->m_localPlayerId)) {
        return;
    }
    CBattlezDlgColors dlg(m_gameManager, 1, true, NULL);
    if (dlg.DoModal() == IDOK) {
        if (ChangeColor(1, IDX(dlg.m_pickedColor))) {
            BroadcastPlayerSlotChanges();
            GetDlgItem(CTRL_PLAYER_COLOR1)->InvalidateRect(NULL, true);
        }
    }
}

RVA(0x000c3a70, 0xd1)
void CMultiStartDlg::OnColor3() {
    CMulti* multi = g_multiState;
    if ((!multi->m_isHost || m_gameManager->GetPlayer(2).IsHumanControlled())
        && (m_gameManager->GetPlayer(2).m_ready
            || m_gameManager->GetPlayer(2).GetNetworkPlayerId() != multi->m_localPlayerId)) {
        return;
    }
    CBattlezDlgColors dlg(m_gameManager, 2, true, NULL);
    if (dlg.DoModal() == IDOK) {
        if (ChangeColor(2, IDX(dlg.m_pickedColor))) {
            BroadcastPlayerSlotChanges();
            GetDlgItem(CTRL_PLAYER_COLOR2)->InvalidateRect(NULL, true);
        }
    }
}

RVA(0x000c3b90, 0xd1)
void CMultiStartDlg::OnColor4() {
    CMulti* multi = g_multiState;
    if ((!multi->m_isHost || m_gameManager->GetPlayer(3).IsHumanControlled())
        && (m_gameManager->GetPlayer(3).m_ready
            || m_gameManager->GetPlayer(3).GetNetworkPlayerId() != multi->m_localPlayerId)) {
        return;
    }
    CBattlezDlgColors dlg(m_gameManager, 3, true, NULL);
    if (dlg.DoModal() == IDOK) {
        if (ChangeColor(3, IDX(dlg.m_pickedColor))) {
            BroadcastPlayerSlotChanges();
            GetDlgItem(CTRL_PLAYER_COLOR3)->InvalidateRect(NULL, true);
        }
    }
}

RVA(0x000c3cb0, 0x128)
void CMultiStartDlg::OnLoadCustom() {
    if (!g_multiState->m_isHost) {
        return;
    }
    CBattlezDlgCustom dlg(NULL);
    if (dlg.DoModal() == IDOK && !dlg.m_customName.IsEmpty()) {
        CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MULTI_WORLD));
        CWnd* mapEdit = mapList->GetWindow(GW_CHILD);
        if (mapEdit == NULL) {
            return;
        }
        dlg.m_customName.MakeLower();
        mapEdit->SetWindowTextA(dlg.m_customName);
        m_usesCustomMap = true;
        g_multiState->m_usesCustomLevel = true;
        g_multiState->m_customLevelName = static_cast<LPCTSTR>(dlg.m_customName);
        g_multiState->m_builtInLevelName = "";
        g_multiState->SendGameConfig(NULL);
    }
}

RVA(0x000c3e30, 0xfe)
void CMultiStartDlg::OnSelchangeMaplist() {
    if (g_multiState->m_isHost) {
        CComboBox* mapList = static_cast<CComboBox*>(GetDlgItem(IDC_MULTI_WORLD));
        if (mapList != NULL) {
            i32 selection = mapList->GetCurSel();
            if (selection != CB_ERR) {
                CString mapName;
                mapList->GetLBText(selection, mapName);
                if (!mapName.IsEmpty()) {
                    m_usesCustomMap = false;
                }
                g_multiState->m_usesCustomLevel = false;
                g_multiState->m_customLevelName = "";
                g_multiState->m_builtInLevelName = static_cast<LPCTSTR>(mapName);
                g_multiState->SendGameConfig(NULL);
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
        g_multiState->BroadcastChatLine(
            const_cast<char*>(static_cast<const char*>(message)),
            false,
            false,
            NULL
        );
    }
}

RVA(0x000c40b0, 0x42)
void CMultiStartDlg::BroadcastPlayerSlotChanges() {
    CMulti* multi = g_multiState;
    if (multi->m_isHost) {
        multi->BroadcastPlayerTable(NULL);
        UpdatePlayers(true);
    } else {
        g_multiState->BroadcastPlayerUpdate(
            m_gameManager->FindPlayerByNetworkId(multi->m_localPlayerId)
        );
    }
}

RVA(0x000c4120, 0xc2)
b32 CMultiStartDlg::EnableChatControls() {
    CWnd* control = GetDlgItem(IDCANCEL);
    control->EnableWindow(true);
    control = GetDlgItem(IDX(IDC_NETCHAT_SEND));
    control->EnableWindow(true);
    control = GetDlgItem(IDC_MULTI_CHAT_INPUT);
    control->EnableWindow(true);
    control = GetDlgItem(IDC_MULTI_CHAT_LOG);
    control->EnableWindow(true);
    CString mapName;
    if (!g_multiState->m_usesCustomLevel) {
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
    b32 localReadyFlag =
        g_multiState->m_isHost ? m_gameManager->GetPlayer(localSlot).m_ready : true;
    for (i32 slot = 0; slot < PLAYER_SLOT_COUNT; slot++) {
        GruntzPlayer* player = &g_gameReg->GetPlayer(slot);
        if (player) {
            if (player->GetNetworkPlayerId() != g_multiState->m_localPlayerId
                && player->IsHumanControlled() && player->IsActive()) {
                hasRemoteHumanPlayer = true;
            }
            CEdit* nameControl = GetNameEditCtrl(slot);
            if ((g_multiState->m_isHost && !player->IsHumanControlled())
                || player->GetNetworkPlayerId() == g_multiState->m_localPlayerId) {
                nameControl->EnableWindow(true);
            } else {
                nameControl->EnableWindow(false);
            }
            CComboBox* typeControl = GetTypeComboBox(slot);
            if (g_multiState->m_isHost && !localReadyFlag
                && player->GetNetworkPlayerId() != g_multiState->m_localPlayerId) {
                typeControl->EnableWindow(true);
            } else {
                typeControl->EnableWindow(false);
            }
            CButton* readyControl = GetReadyCheck(slot);
            if (player->GetNetworkPlayerId() == g_multiState->m_localPlayerId) {
                readyControl->EnableWindow(true);
            } else {
                readyControl->EnableWindow(false);
            }
            if (!player->m_ready && player->IsActive()) {
                readyControl->SetCheck(BST_UNCHECKED);
                allLivePlayersReady = false;
            } else if (player->IsActive()) {
                readyControl->SetCheck(BST_CHECKED);
            } else {
                readyControl->SetCheck(BST_UNCHECKED);
            }
            CComboBox* maxGruntzControl = GetMaxGruntzComboBox(slot);
            maxGruntzControl->EnableWindow(
                g_multiState->m_isHost && player->IsActive() && !localReadyFlag
            );
            SetMaxGruntz(slot, player->IsActive() ? player->GetMaxGruntz() : 0);
            if (!force) {
                if (GetLocalSlot() == slot) {
                    continue;
                }
                if (g_multiState->m_isHost && !player->IsHumanControlled()) {
                    continue;
                }
            }
            if (player->IsActive()) {
                GetNameEditCtrl(slot)->SetWindowTextA(player->GetName());
                if (player->IsHumanControlled()) {
                    CComboBox* typeCombo = GetTypeComboBox(slot);
                    typeCombo->SetCurSel(IDX(MULTI_PLAYER_HUMAN));
                } else {
                    i32 difficulty = IDX(player->GetDifficulty());
                    CComboBox* typeCombo = GetTypeComboBox(slot);
                    typeCombo->SetCurSel(difficulty + IDX(MULTI_PLAYER_COMPUTER_EASY));
                }
                HandleTypeSelchange(slot);
            } else {
                GetNameEditCtrl(slot)->SetWindowTextA("");
                CComboBox* typeCombo = GetTypeComboBox(slot);
                typeCombo->SetCurSel(IDX(MULTI_PLAYER_SLOT_CLOSED));
                HandleTypeSelchange(slot);
            }
        }
    }
    if (g_multiState->m_isHost) {
        CWnd* ok = GetDlgItem(IDOK);
        if (ok == NULL) {
            return false;
        }
        ok->EnableWindow(hasRemoteHumanPlayer & allLivePlayersReady);
    }
    GetDlgItem(CTRL_PLAYER_COLOR0)->Invalidate();
    GetDlgItem(CTRL_PLAYER_COLOR1)->Invalidate();
    GetDlgItem(CTRL_PLAYER_COLOR2)->Invalidate();
    GetDlgItem(CTRL_PLAYER_COLOR3)->Invalidate();
    return true;
}

RVA(0x000c46b0, 0x384)
void CMultiStartDlg::OnUpdate() {
    if (g_updateBusy) {
        return;
    }
    g_updateBusy = true;
    CNetSessionListNode* session = g_multiState->m_netMgr->GetSelectedSession();
    if (session == NULL) {
        return;
    }
    g_multiState->m_netMgr->EnumerateSessionPlayers(session, DPENUMPLAYERS_ALL);
    g_multiState->ResolveLocalPlayer();
    if (g_netStatsTick == 0) {
        g_multiState->BroadcastValueMessage(NETMSG_LATENCY_PROBE, timeGetTime(), 0);
    }
    if (!g_multiState->m_isHost) {
        if (g_netStatsTick == 0) {
            g_multiState->ReportMaxAckLatency();
        }
        EnableWindow(false);
        i32 verificationResult =
            g_multiState->VerifyCustomLevel(session, g_multiState->m_localPlayer);
        EnableWindow(true);
        if (verificationResult != 0) {
            EndDialog(IDOK);
            g_updateBusy = false;
            return;
        }
    } else {
        g_multiState->PollSession();
        if (g_multiState->m_autoCommandDelay) {
            g_multiState->AutoTuneCmdDelay();
        }
    }
    if (++g_netStatsTick > 3) {
        g_netStatsTick = 0;
    }
    if (g_latencyDisplayTick == 0) {
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            GruntzPlayer* player = &g_gameReg->GetPlayer(i);
            CWnd* latencyValueControl;
            CWnd* latencyUnitControl;
            switch (static_cast<PlayerSlot>(i)) {
                case PLAYER_SLOT_0:
                    latencyValueControl = GetDlgItem(CTRL_PLAYER_LATENCY_VALUE0);
                    latencyUnitControl = GetDlgItem(CTRL_PLAYER_LATENCY_UNIT0);
                    break;
                case PLAYER_SLOT_1:
                    latencyValueControl = GetDlgItem(CTRL_PLAYER_LATENCY_VALUE1);
                    latencyUnitControl = GetDlgItem(CTRL_PLAYER_LATENCY_UNIT1);
                    break;
                case PLAYER_SLOT_2:
                    latencyValueControl = GetDlgItem(CTRL_PLAYER_LATENCY_VALUE2);
                    latencyUnitControl = GetDlgItem(CTRL_PLAYER_LATENCY_UNIT2);
                    break;
                case PLAYER_SLOT_3:
                    latencyValueControl = GetDlgItem(CTRL_PLAYER_LATENCY_VALUE3);
                    latencyUnitControl = GetDlgItem(CTRL_PLAYER_LATENCY_UNIT3);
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
    if (g_multiState->m_sessionTerminated) {
        KillTimer(MULTI_START_UPDATE_TIMER);
        g_multiState->ShowNetworkMessage("The game session has been terminated.", 0);
        g_updateBusy = false;
        return;
    }
    if (g_multiState->m_colorSelectionRejected) {
        g_multiState->m_colorSelectionRejected = false;
        g_multiState->ShowNetworkMessage("Someone has already selected that color.", 0);
        g_updateBusy = false;
        return;
    }
    if (g_multiState->m_removedByHost) {
        KillTimer(MULTI_START_UPDATE_TIMER);
        g_multiState->ShowNetworkMessage("You have been removed from the game by the host.", 0);
    } else if (g_multiState->m_gameClosed) {
        KillTimer(MULTI_START_UPDATE_TIMER);
        g_multiState->ShowNetworkMessage("This game is closed.", 0);
    } else if (g_multiState->m_gameFull) {
        KillTimer(MULTI_START_UPDATE_TIMER);
        g_multiState->ShowNetworkMessage("This game is already full.", 0);
    } else if (g_multiState->m_versionMismatch) {
        KillTimer(MULTI_START_UPDATE_TIMER);
        g_multiState->ShowNetworkMessage(
            "This version is not the same as the host computer's version of the game.",
            0
        );
    } else {
        if (g_playerRosterChanged) {
            UpdatePlayers(true);
            EnableChatControls();
            UpdateMapControls();
            UpdateNetControls();
            g_playerRosterChanged = false;
        }
        if (g_multiState->m_gameConfigUpdated) {
            EnableChatControls();
            UpdateMapControls();
            UpdateNetControls();
            g_multiState->m_gameConfigUpdated = false;
        }
        g_updateBusy = false;
        return;
    }
    EndDialog(0);
    g_updateBusy = false;
}

RVA(0x000c4b30, 0x1f)
i32 CMultiStartDlg::GetLocalSlot() {
    GruntzPlayer* player = m_gameManager->FindPlayerByNetworkId(g_multiState->m_localPlayerId);
    if (player == NULL) {
        return -1;
    }
    return player->GetPlayerIndex();
}

RVA(0x000c4b60, 0x77)
b32 CMultiStartDlg::ChangeColor(i32 slot, i32 color) {
    GruntzPlayer* player = &m_gameManager->GetPlayer(slot);
    ColorTint tint = static_cast<ColorTint>(color);
    if (g_multiState->m_isHost) {
        if (!IsPlayerColorAvailable(tint)) {
            g_multiState->ShowNetworkMessage("Someone has already selected that color.", 0);
            return false;
        }
        SetPlayerColorAvailable(player->GetColor(), true);
        SetPlayerColorAvailable(tint, false);
    }
    player->m_color = tint;
    return true;
}

RVA(0x000c4c00, 0x190)
void CMultiStartDlg::OnOK() {
    if (!g_multiState->m_isHost) {
        return;
    }
    // The original tests the addresses of the two functions, not their results.
    if (&CMulti::GetCommandDelay == NULL) {
        return;
    }
    if (&CMulti::GetResendDelay == NULL) {
        return;
    }
    g_multiState->BroadcastPlayerIdMessage(NETMSG_VERIFY_CUSTOM_LEVEL, DPSEND_GUARANTEED);
    b32 usesCustomLevel = g_multiState->m_usesCustomLevel;
    i32 levelChecksum = g_gameReg->ResolveLevelChecksum(
        false,
        false,
        usesCustomLevel,
        0,
        usesCustomLevel ? g_multiState->CustomLevelName() : g_multiState->BuiltInLevelName()
    );
    g_multiState->m_levelChecksumsMatch = false;
    if (!g_multiState->ExchangeLevelChecksums(levelChecksum)) {
        g_multiState->m_customLevelVerificationPending = false;
        EnableWindow(false);
        g_gameReg->ShowModalMessage(
            "Unable to verify custom level with other players. The game will not start."
        );
        EnableWindow(true);
    } else if (g_multiState->m_levelChecksumsMatch) {
        g_multiState->m_customLevelVerificationPending = true;
        CDialog::OnOK();
    } else {
        g_multiState->m_customLevelVerificationPending = false;
        EnableWindow(false);
        g_gameReg->ShowModalMessage("Not all players have the (same) custom level.");
        EnableWindow(true);
    }
}

RVA(0x000c4e00, 0x7)
i32 CMulti::GetCommandDelay() {
    return m_commandDelay;
}

RVA(0x000c4e20, 0x7)
i32 CMulti::GetResendDelay() {
    return m_resendInterval;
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
    g_gameReg->GetPlayer(0).m_maxGruntz = combo->GetCurSel() + 1;
    BroadcastPlayerSlotChanges();
}

RVA(0x000c4f30, 0x33)
void CMultiStartDlg::OnSelchangeMaxgruntz2() {
    CComboBox* combo = GetMaxGruntzComboBox(1);
    g_gameReg->GetPlayer(1).m_maxGruntz = combo->GetCurSel() + 1;
    BroadcastPlayerSlotChanges();
}

RVA(0x000c4f80, 0x33)
void CMultiStartDlg::OnSelchangeMaxgruntz3() {
    CComboBox* combo = GetMaxGruntzComboBox(2);
    g_gameReg->GetPlayer(2).m_maxGruntz = combo->GetCurSel() + 1;
    BroadcastPlayerSlotChanges();
}

RVA(0x000c4fd0, 0x33)
void CMultiStartDlg::OnSelchangeMaxgruntz4() {
    CComboBox* combo = GetMaxGruntzComboBox(3);
    g_gameReg->GetPlayer(3).m_maxGruntz = combo->GetCurSel() + 1;
    BroadcastPlayerSlotChanges();
}

RVA(0x000c5020, 0x95)
void CMultiStartDlg::OnSelchangeNetlist() {
    if (!g_multiState->m_isHost) {
        return;
    }
    i32 cmdDelay, resendDelay;
    HWND dialogHwnd = GetSafeHwnd();
    m_latencyList->GetSelItemData(dialogHwnd, IDC_MULTI_LATENCY, &cmdDelay, &resendDelay);
    if (cmdDelay != 0 || resendDelay != 0) {
        g_multiState->m_commandDelay = cmdDelay;
        g_multiState->m_resendInterval = resendDelay;
        g_multiState->m_autoCommandDelay = false;
        g_multiState->SendGameConfig(NULL);
    } else {
        g_multiState->m_autoCommandDelay = true;
    }
}

RVA(0x000c50f0, 0x9b)
void CMultiStartDlg::CommitReadySelection(i32 slot) {
    CButton* readyCheck = GetReadyCheck(slot);
    if (!readyCheck) {
        return;
    }
    b32 checked = readyCheck->GetCheck();
    GruntzPlayer* player = &g_gameReg->GetPlayer(slot);
    if (!player) {
        return;
    }
    if (checked) {
        player->m_ready = true;
    } else {
        player->m_ready = false;
    }
    if (g_multiState->m_isHost) {
        g_multiState->BroadcastPlayerTable(NULL);
        UpdatePlayers(true);
        EnableChatControls();
        UpdateMapControls();
        UpdateNetControls();
    } else {
        g_multiState->BroadcastPlayerUpdate(player);
    }
}

RVA(0x000c51c0, 0x8)
void CMultiStartDlg::OnReady1() {
    CommitReadySelection(0);
}

RVA(0x000c51e0, 0x8)
void CMultiStartDlg::OnReady2() {
    CommitReadySelection(1);
}

RVA(0x000c5200, 0x8)
void CMultiStartDlg::OnReady3() {
    CommitReadySelection(2);
}

RVA(0x000c5220, 0x8)
void CMultiStartDlg::OnReady4() {
    CommitReadySelection(3);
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
        g_multiState->m_commandDelay,
        g_multiState->m_resendInterval
    );
    AddChatMessage(message);
}
