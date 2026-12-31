#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/Dialogs.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>

RVA(0x000234a0, 0x1e)
CCheckpointDlg::CCheckpointDlg(CWnd* pParent) : CDialog(IDD, pParent) {}

RVA_COMPGEN(0x000234d0, 0x1e, ??_GCCheckpointDlg@@UAEPAXI@Z)
RVA_COMPGEN(0x00023500, 0x5, ??1CCheckpointDlg@@UAE@XZ)

RVA(0x00023520, 0x3e)
void CCheckpointDlg::DoDataExchange(CDataExchange* pDX) {
    if (!pDX->m_bSaveAndValidate) {
        NetLobby::g_curDlg = GetSafeHwnd();
        CButton* doNotAsk = static_cast<CButton*>(GetDlgItem(IDC_CHECKPOINT_DO_NOT_ASK));
        doNotAsk->SetCheck(BST_UNCHECKED);
    }
}

RVA(0x00023570, 0x6)
DATA_MESSAGE_MAP(0x001e94b8, 0x001e94c0)
BEGIN_MESSAGE_MAP(CCheckpointDlg, CDialog)
    ON_BN_CLICKED(IDC_CHECKPOINT_DO_NOT_ASK, CCheckpointDlg::OnToggleCheckpointPrompts)
END_MESSAGE_MAP()

RVA(0x00023590, 0x31)
void CCheckpointDlg::OnToggleCheckpointPrompts() {
    CButton* doNotAsk = static_cast<CButton*>(GetDlgItem(IDC_CHECKPOINT_DO_NOT_ASK));
    i32 checked = doNotAsk->GetCheck();
    CGruntzMgr* gameManager = g_gameReg;
    gameManager->m_isCheckpointPrompts = checked == BST_UNCHECKED;
}
