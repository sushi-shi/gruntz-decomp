#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/Dialogs.h>

#include <ButeMgr/ButeMgr.h>
#include <Enums.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/ColorTintRef.h>
#include <Gruntz/CustomMapSelection.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Multi.h>
#include <Gruntz/MultiStartDlg.h>
#include <Gruntz/MultiStartDlgCtrlId.h>
#include <Gruntz/NetLobby.h>
#include <Gruntz/PlayStringId.h>
#include <RegMgr/RegMgr.h>
#include <RezMgr/rezmgr.h>

#include <stdio.h>
#include <string.h>

static const i32 s_noComputerPlayer = -1;

DATA(0x00229c50)
ColorTint g_lastColours[PLAYER_SLOT_COUNT];
DATA(0x00229cf0)
i32 g_lastDiffs[PLAYER_SLOT_COUNT];
DATA(0x00229d00)
i32 g_lastMaxGruntz[PLAYER_SLOT_COUNT];

DATA(0x00229d10)
WNDPROC g_savedBattlezMapEditProc;
DATA(0x00229d14)
b32 g_battlezResetOptions;

static LRESULT CALLBACK BattlezMapComboEditProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

RVA(0x00014b10, 0x5)
void CBattlezDlg::OnPaint() {
    Default();
}

RVA(0x00014b30, 0x64)
CBattlezDlg::CBattlezDlg(CGruntzMgr* gameManager, CWnd* pParent) : CDialog(IDD, pParent) {
    m_gameManager = gameManager;
    m_usesCustomMap = false;
}

RVA_COMPGEN(0x00014bc0, 0x3, ?Serialize@CObject@@UAEXAAVCArchive@@@Z)
RVA_COMPGEN(0x00014be0, 0x1, ?AssertValid@CObject@@UBEXXZ)
RVA_COMPGEN(0x00014c00, 0x3, ?Dump@CObject@@UBEXAAVCDumpContext@@@Z)
RVA_COMPGEN(0x00014c20, 0xd, ?BeginModalState@CWnd@@UAEXXZ)
RVA_COMPGEN(0x00014c40, 0xd, ?EndModalState@CWnd@@UAEXXZ)
RVA_COMPGEN(0x00014c60, 0x1e, ??_GCBattlezDlg@@UAEPAXI@Z)
RVA_COMPGEN(0x00014c90, 0x47, ??1CBattlezDlg@@UAE@XZ)

RVA(0x00014d00, 0xa68)
void CBattlezDlg::DoDataExchange(CDataExchange* pDX) {
    CRegMgr* reg = g_gameReg->m_settings;
    char text[0x100];
    i32 i;

    if (!pDX->m_bSaveAndValidate) {
        i32 defaultMax = g_buteMgr.GetDword("Battlez", "DefaultMaxGruntz", 8);
        for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
            sprintf(text, "LastMaxGruntz%d", i);
            g_lastMaxGruntz[i] = reg->Get(text, defaultMax);
            sprintf(text, "LastDiff%d", i);
            g_lastDiffs[i] = reg->Get(text, IDX(BZDIFF_NORMAL));
            sprintf(text, "LastColour%d", i);
            g_lastColours[i] =
                static_cast<ColorTint>(reg->Get(text, IDX(g_gameReg->GetPlayer(i).GetColor())));
            g_gameReg->GetPlayer(i).m_color = g_lastColours[i];
        }

        CEdit* mapEdit = static_cast<CEdit*>(GetDlgItem(IDX(IDC_MULTI_WORLD))->GetWindow(GW_CHILD));
        if (mapEdit == NULL) {
            return;
        }
        mapEdit->SetReadOnly(true);
        mapEdit->SetWindowTextA("");

        CComboBox* mapCombo = static_cast<CComboBox*>(GetDlgItem(IDX(IDC_MULTI_WORLD)));
        CRezDir* worlds = m_gameManager->m_resourceArchive->GetDirFromPath("GAME_BATTLEZ");
        if (worlds == NULL) {
            return;
        }
        CRezItm* entry = worlds->GetFirstItem(worlds->GetFirstType());
        b32 first = true;
        while (entry != NULL) {
            CString fileName(entry->GetName());
            fileName.MakeLower();
            CString mapName;
            char c = 0;
            for (i32 pos = 0; pos < fileName.GetLength() && c != '.'; pos++) {
                c = fileName[pos];
                if (c != '.') {
                    mapName += c;
                }
            }
            mapCombo->AddString(mapName);
            if (first) {
                first = false;
                mapEdit->SetWindowTextA(mapName);
            }
            entry = worlds->GetNextItem(entry);
        }
        mapCombo->SetCurSel(0);
        HWND editHwnd = mapEdit->GetSafeHwnd();
        g_savedBattlezMapEditProc =
            reinterpret_cast<WNDPROC>(GetWindowLongA(editHwnd, GWL_WNDPROC));
        SetWindowLongA(editHwnd, GWL_WNDPROC, reinterpret_cast<LONG>(BattlezMapComboEditProc));

        GetDlgItem(IDX(IDC_MULTI_GAME_NAME))->SetWindowTextA("Battlez Setup");
        NetLobby::g_curDlg = GetSafeHwnd();

        for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
            if (i != 0) {
                GetPlayerTypeControl(i)->AddString("None");
                GetPlayerTypeControl(i)->AddString("Computer (easy)");
                GetPlayerTypeControl(i)->AddString("Computer (normal)");
                GetPlayerTypeControl(i)->AddString("Computer (difficult)");
            } else {
                GetPlayerTypeControl(i)->AddString("Human");
            }
        }
        SetPlayerTypeSelection(0, 0);
        SetPlayerTypeSelection(1, IDX(MULTI_PLAYER_COMPUTER_NORMAL));
        SetPlayerTypeSelection(2, IDX(MULTI_PLAYER_COMPUTER_NORMAL));
        SetPlayerTypeSelection(3, IDX(MULTI_PLAYER_COMPUTER_NORMAL));

        if (g_battlezResetOptions) {
            m_gameManager->GetPlayer(1).m_difficulty = BZDIFF_NORMAL;
            m_gameManager->GetPlayer(2).m_difficulty = BZDIFF_NORMAL;
            m_gameManager->GetPlayer(3).m_difficulty = BZDIFF_NORMAL;
        } else {
            for (i = 1; i < PLAYER_SLOT_COUNT; i++) {
                if (g_lastDiffs[i] != s_noComputerPlayer) {
                    SetPlayerTypeSelection(i, g_lastDiffs[i] + IDX(MULTI_PLAYER_COMPUTER_EASY));
                    m_gameManager->GetPlayer(i).m_difficulty =
                        static_cast<BattlezDifficulty>(g_lastDiffs[i]);
                } else {
                    SetPlayerTypeSelection(i, IDX(MULTI_PLAYER_SLOT_CLOSED));
                }
            }
        }

        SetPlayerName(0, "Player");
        SetPlayerName(1, "Zed");
        SetPlayerName(2, "Serra");
        SetPlayerName(3, "Jebediah");
        SetMaxGruntzSelection(0, defaultMax);
        SetMaxGruntzSelection(1, defaultMax);
        SetMaxGruntzSelection(2, defaultMax);
        SetMaxGruntzSelection(3, defaultMax);
        for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
            if (!g_battlezResetOptions) {
                SetMaxGruntzSelection(i, g_lastMaxGruntz[i]);
                m_gameManager->GetPlayer(i).m_maxGruntz = g_lastMaxGruntz[i];
            }
            GruntzPlayer* player = &m_gameManager->GetPlayer(i);
            if (player != NULL) {
                player->m_active = true;
            }
        }
        for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CEdit* nameControl = GetPlayerNameControl(i);
            if (nameControl != NULL) {
                nameControl->LimitText(9);
            }
        }

        mapCombo->EnableWindow(true);
        CWnd* customButton = GetDlgItem(IDX(IDC_MULTI_CUSTOM_WORLD));
        customButton->EnableWindow(true);
        CWnd* okButton = GetDlgItem(IDOK);
        okButton->EnableWindow(true);
        CWnd* cancelButton = GetDlgItem(IDCANCEL);
        cancelButton->EnableWindow(true);
        for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CComboBox* typeControl = GetPlayerTypeControl(i);
            CEdit* nameControl = GetPlayerNameControl(i);
            CWnd* colorControl = GetPlayerColorControl(i);
            CComboBox* maxGruntzControl = GetMaxGruntzControl(i);
            nameControl->EnableWindow(true);
            nameControl->SetReadOnly(false);
            colorControl->EnableWindow(true);
            typeControl->EnableWindow(true);
            maxGruntzControl->EnableWindow(true);
            if (GetPlayerTypeSelection(i) == IDX(MULTI_PLAYER_SLOT_CLOSED)) {
                nameControl->EnableWindow(false);
                if (i != 0) {
                    colorControl->EnableWindow(false);
                }
                if (i != 0) {
                    maxGruntzControl->EnableWindow(false);
                }
            }
        }
        if (GetPlayerTypeSelection(1) || GetPlayerTypeSelection(2) || GetPlayerTypeSelection(3)) {
            GetDlgItem(IDOK)->EnableWindow(true);
        } else {
            GetDlgItem(IDOK)->EnableWindow(false);
        }

        CustomMapSelection customMap =
            static_cast<CustomMapSelection>(reg->Get("CustomMap", IDX(CUSTOM_MAP_UNINITIALIZED)));
        if (customMap != CUSTOM_MAP_UNINITIALIZED) {
            DWORD size = sizeof(text);
            reg->Get("LastMap", text, size, "");
            m_usesCustomMap = IDX(customMap);
            if (customMap != CUSTOM_MAP_STANDARD) {
                char path[0x100];
                sprintf(path, "custom\\%s", text);
                FILE* file = fopen(path, "rb");
                if (file != NULL) {
                    CWnd* edit = GetDlgItem(IDX(IDC_MULTI_WORLD))->GetWindow(GW_CHILD);
                    if (edit == NULL) {
                        return;
                    }
                    edit->SetWindowTextA(text);
                    fclose(file);
                }
            } else {
                CWnd* edit = GetDlgItem(IDX(IDC_MULTI_WORLD))->GetWindow(GW_CHILD);
                if (edit == NULL) {
                    return;
                }
                edit->SetWindowTextA(text);
            }
        } else {
            CWnd* edit = GetDlgItem(IDX(IDC_MULTI_WORLD))->GetWindow(GW_CHILD);
            CString trainingWorld;
            if (trainingWorld.LoadString(IDS_TRAINING_WORLD_NAME)) {
                edit->SetWindowTextA(trainingWorld);
                SetMaxGruntzSelection(0, 15);
                SetMaxGruntzSelection(1, 1);
                SetMaxGruntzSelection(2, 1);
                SetMaxGruntzSelection(3, 1);
                m_gameManager->GetPlayer(0).m_maxGruntz = 15;
                m_gameManager->GetPlayer(1).m_maxGruntz = 1;
                m_gameManager->GetPlayer(2).m_maxGruntz = 1;
                m_gameManager->GetPlayer(3).m_maxGruntz = 1;
                for (i = 1; i < PLAYER_SLOT_COUNT; i++) {
                    SetPlayerTypeSelection(i, IDX(MULTI_PLAYER_COMPUTER_EASY));
                    GetPlayerNameControl(i)->EnableWindow(true);
                    GetPlayerTypeControl(i)->EnableWindow(true);
                    GetPlayerColorControl(i)->EnableWindow(true);
                    GetMaxGruntzControl(i)->EnableWindow(true);
                }
            }
            m_usesCustomMap = false;
        }
    } else {
        CWnd* mapEdit = GetDlgItem(IDX(IDC_MULTI_WORLD))->GetWindow(GW_CHILD);
        if (mapEdit == NULL) {
            return;
        }
        mapEdit->GetWindowTextA(m_worldName);
        reg->Set("LastMap", m_worldName);
        reg->Set("CustomMap", m_usesCustomMap);

        for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CEdit* nameControl = GetPlayerNameControl(i);
            if (nameControl != NULL) {
                CString name;
                nameControl->GetWindowTextA(name);
                m_gameManager->GetPlayer(i).m_name = name;
            }
        }
        for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
            i32 selection = GetPlayerTypeControl(i)->GetCurSel();
            if (selection != IDX(MULTI_PLAYER_SLOT_CLOSED)) {
                m_gameManager->GetPlayer(i).m_active = true;
                m_gameManager->GetPlayer(i).m_difficulty =
                    static_cast<BattlezDifficulty>(selection - IDX(MULTI_PLAYER_COMPUTER_EASY));
            } else {
                m_gameManager->GetPlayer(i).m_active = false;
                m_gameManager->GetPlayer(i).m_difficulty = BZDIFF_NORMAL;
            }
        }
        if (g_battlezResetOptions) {
            g_battlezResetOptions = false;
        }
        CRegMgr* settings = g_gameReg->m_settings;
        g_buteMgr.GetDword("Battlez", "DefaultMaxGruntz", 8);
        for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
            sprintf(text, "LastMaxGruntz%d", i);
            settings->Set(text, GetMaxGruntzSelection(i));
            sprintf(text, "LastDiff%d", i);
            if (m_gameManager->GetPlayer(i).IsActive()) {
                settings->Set(text, IDX(m_gameManager->GetPlayer(i).GetDifficulty()));
            } else {
                settings->Set(text, s_noComputerPlayer);
            }
            sprintf(text, "LastColour%d", i);
            settings->Set(text, IDX(g_gameReg->GetPlayer(i).GetColor()));
        }
        NetLobby::g_curDlg = NULL;
    }
    PaintPlayerColorControls();
}

RVA(0x00015a10, 0x70)
static LRESULT CALLBACK BattlezMapComboEditProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_SETTEXT) {
        if (strcmp("", reinterpret_cast<LPCTSTR>(lParam)) == 0) {
            return 0;
        }
    }
    return CallWindowProcA(g_savedBattlezMapEditProc, hWnd, msg, wParam, lParam);
}

RVA(0x00015aa0, 0x6)
DATA_MESSAGE_MAP(0x001e88b0, 0x001e88b8)
BEGIN_MESSAGE_MAP(CBattlezDlg, CDialog)
    ON_CBN_SELCHANGE(CTRL_PLAYER_TYPE0, CBattlezDlg::OnPlayerTypeSelection0)
    ON_CBN_SELCHANGE(CTRL_PLAYER_TYPE1, CBattlezDlg::OnPlayerTypeSelection1)
    ON_CBN_SELCHANGE(CTRL_PLAYER_TYPE2, CBattlezDlg::OnPlayerTypeSelection2)
    ON_CBN_SELCHANGE(CTRL_PLAYER_TYPE3, CBattlezDlg::OnPlayerTypeSelection3)
    ON_WM_MEASUREITEM()
    ON_WM_DRAWITEM()
    ON_BN_CLICKED(CTRL_PLAYER_COLOR0, CBattlezDlg::OnPlayerColor0)
    ON_BN_CLICKED(CTRL_PLAYER_COLOR1, CBattlezDlg::OnPlayerColor1)
    ON_BN_CLICKED(CTRL_PLAYER_COLOR2, CBattlezDlg::OnPlayerColor2)
    ON_BN_CLICKED(CTRL_PLAYER_COLOR3, CBattlezDlg::OnPlayerColor3)
    ON_BN_CLICKED(IDC_MULTI_CUSTOM_WORLD, CBattlezDlg::OnCustomWorld)
    ON_CBN_SELCHANGE(IDC_MULTI_WORLD, CBattlezDlg::OnWorldSelectionChange)
    ON_EN_KILLFOCUS(CTRL_PLAYER_NAME0, CBattlezDlg::OnPlayerNameKillFocus0)
    ON_EN_KILLFOCUS(CTRL_PLAYER_NAME1, CBattlezDlg::OnPlayerNameKillFocus1)
    ON_EN_KILLFOCUS(CTRL_PLAYER_NAME2, CBattlezDlg::OnPlayerNameKillFocus2)
    ON_EN_KILLFOCUS(CTRL_PLAYER_NAME3, CBattlezDlg::OnPlayerNameKillFocus3)
    ON_EN_CHANGE(CTRL_PLAYER_NAME1, CBattlezDlg::OnPlayerNameChange1)
    ON_EN_CHANGE(CTRL_PLAYER_NAME0, CBattlezDlg::OnPlayerNameChange0)
    ON_EN_CHANGE(CTRL_PLAYER_NAME2, CBattlezDlg::OnPlayerNameChange2)
    ON_EN_CHANGE(CTRL_PLAYER_NAME3, CBattlezDlg::OnPlayerNameChange3)
    ON_WM_PAINT()
    ON_CBN_SELCHANGE(CTRL_PLAYER_MAX_GRUNTZ0, CBattlezDlg::OnMaxGruntzSelection0)
    ON_CBN_SELCHANGE(CTRL_PLAYER_MAX_GRUNTZ1, CBattlezDlg::OnMaxGruntzSelection1)
    ON_CBN_SELCHANGE(CTRL_PLAYER_MAX_GRUNTZ2, CBattlezDlg::OnMaxGruntzSelection2)
    ON_CBN_SELCHANGE(CTRL_PLAYER_MAX_GRUNTZ3, CBattlezDlg::OnMaxGruntzSelection3)
END_MESSAGE_MAP()

RVA(0x00015ac0, 0x60)
CComboBox* CBattlezDlg::GetPlayerTypeControl(i32 slot) {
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

RVA(0x00015b40, 0x60)
CEdit* CBattlezDlg::GetPlayerNameControl(i32 slot) {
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

RVA(0x00015bc0, 0x60)
CComboBox* CBattlezDlg::GetMaxGruntzControl(i32 slot) {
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

RVA(0x00015c40, 0x60)
CWnd* CBattlezDlg::GetPlayerColorControl(i32 slot) {
    CWnd* result = NULL;
    switch (static_cast<PlayerSlot>(slot)) {
        case PLAYER_SLOT_0:
            result = GetDlgItem(CTRL_PLAYER_COLOR0);
            break;
        case PLAYER_SLOT_1:
            result = GetDlgItem(CTRL_PLAYER_COLOR1);
            break;
        case PLAYER_SLOT_2:
            result = GetDlgItem(CTRL_PLAYER_COLOR2);
            break;
        case PLAYER_SLOT_3:
            result = GetDlgItem(CTRL_PLAYER_COLOR3);
            break;
    }
    return result;
}

RVA(0x00015cc0, 0x23)
i32 CBattlezDlg::SetPlayerTypeSelection(i32 slot, i32 selection) {
    CComboBox* control = GetPlayerTypeControl(slot);
    return control->SetCurSel(selection);
}

RVA(0x00015d00, 0x20)
i32 CBattlezDlg::GetPlayerTypeSelection(i32 slot) {
    CComboBox* control = GetPlayerTypeControl(slot);
    return control->GetCurSel();
}

RVA(0x00015d30, 0x21)
i32 CBattlezDlg::GetMaxGruntzSelection(i32 slot) {
    CComboBox* control = GetMaxGruntzControl(slot);
    return control->GetCurSel() + 1;
}

RVA(0x00015d70, 0x24)
i32 CBattlezDlg::SetMaxGruntzSelection(i32 slot, i32 count) {
    CComboBox* control = GetMaxGruntzControl(slot);
    return control->SetCurSel(count - 1);
}

RVA(0x00015db0, 0x19)
void CBattlezDlg::SetPlayerName(i32 slot, const char* name) {
    CEdit* control = GetPlayerNameControl(slot);
    control->SetWindowTextA(name);
}

RVA(0x00015de0, 0x5f)
void CBattlezDlg::OnPlayerTypeSelection0() {
    UpdatePlayerSlotEnabled(0);
    OnPlayerOptionsChanged();
    if (GetPlayerTypeSelection(1) || GetPlayerTypeSelection(2) || GetPlayerTypeSelection(3)) {
        GetDlgItem(IDOK)->EnableWindow(true);
    } else {
        GetDlgItem(IDOK)->EnableWindow(false);
    }
}

RVA(0x00015e60, 0x5f)
void CBattlezDlg::OnPlayerTypeSelection1() {
    UpdatePlayerSlotEnabled(1);
    OnPlayerOptionsChanged();
    if (GetPlayerTypeSelection(1) || GetPlayerTypeSelection(2) || GetPlayerTypeSelection(3)) {
        GetDlgItem(IDOK)->EnableWindow(true);
    } else {
        GetDlgItem(IDOK)->EnableWindow(false);
    }
}

RVA(0x00015ee0, 0x5f)
void CBattlezDlg::OnPlayerTypeSelection2() {
    UpdatePlayerSlotEnabled(2);
    OnPlayerOptionsChanged();
    if (GetPlayerTypeSelection(1) || GetPlayerTypeSelection(2) || GetPlayerTypeSelection(3)) {
        GetDlgItem(IDOK)->EnableWindow(true);
    } else {
        GetDlgItem(IDOK)->EnableWindow(false);
    }
}

RVA(0x00015f60, 0x5f)
void CBattlezDlg::OnPlayerTypeSelection3() {
    UpdatePlayerSlotEnabled(3);
    OnPlayerOptionsChanged();
    if (GetPlayerTypeSelection(1) || GetPlayerTypeSelection(2) || GetPlayerTypeSelection(3)) {
        GetDlgItem(IDOK)->EnableWindow(true);
    } else {
        GetDlgItem(IDOK)->EnableWindow(false);
    }
}

RVA(0x00015fe0, 0xbe)
void CBattlezDlg::UpdatePlayerSlotEnabled(i32 slot) {
    CComboBox* typeControl = GetPlayerTypeControl(slot);
    CEdit* nameControl = GetPlayerNameControl(slot);
    CWnd* colorControl = GetPlayerColorControl(slot);
    CComboBox* maxGruntzControl = GetMaxGruntzControl(slot);
    if (slot == 0) {
        return;
    }
    GruntzPlayer* player = &m_gameManager->GetPlayer(slot);
    if (typeControl->GetCurSel() != IDX(MULTI_PLAYER_SLOT_CLOSED)) {
        nameControl->EnableWindow(true);
        colorControl->EnableWindow(true);
        player->m_active = true;
        maxGruntzControl->EnableWindow(true);
    } else {
        nameControl->EnableWindow(false);
        colorControl->EnableWindow(false);
        player->m_active = false;
        maxGruntzControl->EnableWindow(false);
    }
}

RVA(0x000160d0, 0xb)
BOOL CBattlezDlg::OnInitDialog() {
    CDialog::OnInitDialog();
    return TRUE;
}

RVA(0x000160f0, 0x245)
void CBattlezDlg::PaintPlayerColorControls() {
    CPaintDC dc(this);
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CWnd* colorControl = GetPlayerColorControl(i);
        if (colorControl == NULL) {
            continue;
        }

        CRect rect;
        colorControl->GetClientRect(&rect);
        colorControl->ClientToScreen(&rect);
        ScreenToClient(&rect);
        CBrush brush;
        if (colorControl->IsWindowEnabled()) {
            GetRandomNumber();
            GetRandomNumber();
            i32 shade = GetRandomNumber() % 0xff;
            brush.CreateSolidBrush(RGB(shade, shade, shade));
        } else {
            brush.CreateSolidBrush(RGB(128, 128, 128));
        }
        rect.left += 2;
        rect.top += 2;
        rect.right -= 2;
        rect.bottom -= 2;
        dc.FillRect(&rect, &brush);
    }
}

RVA_COMPGEN(0x000163e0, 0x20, ??_GCObject@@UAEPAXI@Z)
RVA_COMPGEN(0x00016410, 0x7, ??1CObject@@UAE@XZ)
RVA_COMPGEN(0x00016430, 0x1e, ??_GCGdiObject@@UAEPAXI@Z)
RVA_COMPGEN(0x00016460, 0x46, ??1CGdiObject@@UAE@XZ)

RVA_COMPGEN(0x000164d0, 0x1e, ??_GCBrush@@UAEPAXI@Z)
RVA_COMPGEN(0x00016500, 0x46, ??1CBrush@@UAE@XZ)

RVA(0x00016570, 0x12)
void CBattlezDlg::OnMeasureItem(i32 nIDCtl, MEASUREITEMSTRUCT* lpmis) {
    CWnd::OnMeasureItem(nIDCtl, lpmis);
}

RVA(0x000165a0, 0x5c0)
void CBattlezDlg::OnDrawItem(i32 nIDCtl, DRAWITEMSTRUCT* lpdis) {
    COLORREF color;
    b32 shouldDraw = false;
    switch (nIDCtl) {
        case CTRL_PLAYER_COLOR0:
            if (GetPlayerColorControl(0)->IsWindowEnabled()) {
                color = TintColorRef(m_gameManager->GetPlayer(0).GetColor());
            } else {
                color = RGB(200, 200, 200);
            }
            shouldDraw = true;
            break;
        case CTRL_PLAYER_COLOR1:
            if (GetPlayerColorControl(1)->IsWindowEnabled()) {
                color = TintColorRef(m_gameManager->GetPlayer(1).GetColor());
            } else {
                color = RGB(200, 200, 200);
            }
            shouldDraw = true;
            break;
        case CTRL_PLAYER_COLOR2:
            if (GetPlayerColorControl(2)->IsWindowEnabled()) {
                color = TintColorRef(m_gameManager->GetPlayer(2).GetColor());
            } else {
                color = RGB(200, 200, 200);
            }
            shouldDraw = true;
            break;
        case CTRL_PLAYER_COLOR3:
            if (GetPlayerColorControl(3)->IsWindowEnabled()) {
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
    CWnd::OnDrawItem(nIDCtl, lpdis);
}

RVA(0x00016cd0, 0x98)
void CBattlezDlg::OnPlayerColor0() {
    CBattlezDlgColors dlg(m_gameManager, 0, false, NULL);
    if (dlg.DoModal() == IDOK) {
        if (SetPlayerColor(0, dlg.m_pickedColor)) {
            OnPlayerOptionsChanged();
            GetDlgItem(CTRL_PLAYER_COLOR0)->InvalidateRect(NULL, true);
        }
    }
}
RVA_COMPGEN(0x00016da0, 0x5, ??1CBattlezDlgColors@@UAE@XZ)

RVA(0x00016dc0, 0x97)
void CBattlezDlg::OnPlayerColor1() {
    CBattlezDlgColors dlg(m_gameManager, 1, false, NULL);
    if (dlg.DoModal() == IDOK) {
        if (SetPlayerColor(1, dlg.m_pickedColor)) {
            OnPlayerOptionsChanged();
            GetDlgItem(CTRL_PLAYER_COLOR1)->InvalidateRect(NULL, true);
        }
    }
}

RVA(0x00016e90, 0x98)
void CBattlezDlg::OnPlayerColor2() {
    CBattlezDlgColors dlg(m_gameManager, 2, false, NULL);
    if (dlg.DoModal() == IDOK) {
        if (SetPlayerColor(2, dlg.m_pickedColor)) {
            OnPlayerOptionsChanged();
            GetDlgItem(CTRL_PLAYER_COLOR2)->InvalidateRect(NULL, true);
        }
    }
}

RVA(0x00016f60, 0x98)
void CBattlezDlg::OnPlayerColor3() {
    CBattlezDlgColors dlg(m_gameManager, 3, false, NULL);
    if (dlg.DoModal() == IDOK) {
        if (SetPlayerColor(3, dlg.m_pickedColor)) {
            OnPlayerOptionsChanged();
            GetDlgItem(CTRL_PLAYER_COLOR3)->InvalidateRect(NULL, true);
        }
    }
}

RVA(0x00017030, 0xc1)
void CBattlezDlg::OnCustomWorld() {
    CBattlezDlgCustom dlg(NULL);
    if (dlg.DoModal() == IDOK) {
        if (!dlg.m_customName.IsEmpty()) {
            dlg.m_customName.MakeLower();
            CWnd* mapEdit = GetDlgItem(IDX(IDC_MULTI_WORLD))->GetWindow(GW_CHILD);
            if (mapEdit == NULL) {
                return;
            }
            mapEdit->SetWindowTextA(dlg.m_customName);
            m_usesCustomMap = true;
        }
    }
}

RVA_COMPGEN(0x00017140, 0x47, ??1CBattlezDlgCustom@@UAE@XZ)

RVA(0x000171b0, 0xca)
void CBattlezDlg::OnWorldSelectionChange() {
    CComboBox* mapCombo = static_cast<CComboBox*>(GetDlgItem(IDX(IDC_MULTI_WORLD)));
    if (mapCombo == NULL) {
        return;
    }
    i32 selection = mapCombo->GetCurSel();
    if (selection == CB_ERR) {
        return;
    }
    CString worldName;
    mapCombo->GetLBText(selection, worldName);
    if (!worldName.IsEmpty()) {
        CWnd* mapEdit = GetDlgItem(IDX(IDC_MULTI_WORLD))->GetWindow(GW_CHILD);
        if (mapEdit != NULL) {
            mapEdit->SetWindowTextA(worldName);
            m_usesCustomMap = false;
        }
    }
}

RVA(0x000172c0, 0x8)
void CBattlezDlg::OnPlayerNameKillFocus0() {
    ReadPlayerName(0);
}

RVA(0x000172e0, 0x8)
void CBattlezDlg::OnPlayerNameKillFocus1() {
    ReadPlayerName(1);
}

RVA(0x00017300, 0x8)
void CBattlezDlg::OnPlayerNameKillFocus2() {
    ReadPlayerName(2);
}

RVA(0x00017320, 0x8)
void CBattlezDlg::OnPlayerNameKillFocus3() {
    ReadPlayerName(3);
}

RVA(0x00017340, 0x73)
void CBattlezDlg::ReadPlayerName(i32 slot) {
    CString name;
    GetPlayerNameControl(slot)->GetWindowText(name);
    if (strlen(name) == 0) {
        return;
    }
}

RVA(0x000173e0, 0x1)
void CBattlezDlg::OnPlayerOptionsChanged() {}

// @identity-TODO BattlezNoOp: no caller or operand proves the name or a receiver.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00017400, 0x1)
void BattlezNoOp() {}

// @identity-TODO BattlezNoOpArg: `ret 4` proves one callee-popped dword, not the
// name or a receiver.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00017420, 0x3)
void __stdcall BattlezNoOpArg(i32) {}

// @identity-TODO UnusedMsgHandler: no caller proves the name or the receiver.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00017440, 0x3)
i32 CBattlezDlg::UnusedMsgHandler() {
    return 0;
}

RVA(0x00017460, 0x22)
b32 CBattlezDlg::SetPlayerColor(i32 slot, ColorTint color) {
    m_gameManager->GetPlayer(slot).m_color = color;
    return true;
}

RVA(0x000174a0, 0x5)
void CBattlezDlg::OnOK() {
    CDialog::OnOK();
}

RVA(0x000174c0, 0x8)
void CBattlezDlg::OnPlayerNameChange0() {
    HandlePlayerNameChange(0);
}

RVA(0x000174e0, 0x8)
void CBattlezDlg::OnPlayerNameChange1() {
    HandlePlayerNameChange(1);
}

RVA(0x00017500, 0x8)
void CBattlezDlg::OnPlayerNameChange2() {
    HandlePlayerNameChange(2);
}

RVA(0x00017520, 0x8)
void CBattlezDlg::OnPlayerNameChange3() {
    HandlePlayerNameChange(3);
}

RVA(0x00017540, 0x3)
void CBattlezDlg::HandlePlayerNameChange(i32) {}

RVA(0x00017560, 0x28)
void CBattlezDlg::OnMaxGruntzSelection0() {
    g_gameReg->GetPlayer(0).m_maxGruntz = GetMaxGruntzControl(0)->GetCurSel() + 1;
}

RVA(0x000175a0, 0x28)
void CBattlezDlg::OnMaxGruntzSelection1() {
    g_gameReg->GetPlayer(1).m_maxGruntz = GetMaxGruntzControl(1)->GetCurSel() + 1;
}

RVA(0x000175e0, 0x28)
void CBattlezDlg::OnMaxGruntzSelection2() {
    g_gameReg->GetPlayer(2).m_maxGruntz = GetMaxGruntzControl(2)->GetCurSel() + 1;
}

RVA(0x00017620, 0x28)
void CBattlezDlg::OnMaxGruntzSelection3() {
    g_gameReg->GetPlayer(3).m_maxGruntz = GetMaxGruntzControl(3)->GetCurSel() + 1;
}
