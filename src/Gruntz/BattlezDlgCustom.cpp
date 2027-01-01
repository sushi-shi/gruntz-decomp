#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Gruntz/Dialogs.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Ints.h>
#include <MsgParam.h>

#include <direct.h>
#include <io.h>

RVA_DYNINIT(0x00017d60, 0x5, N)
RVA_DYNINIT(0x00017d80, 0x1a, N)
RVA_DYNINIT(0x00017db0, 0x5, NE)
RVA_DYNINIT(0x00017dd0, 0x1a, NE)
RVA_DYNINIT(0x00017e00, 0x5, E)
RVA_DYNINIT(0x00017e20, 0x1f, E)
RVA_DYNINIT(0x00017e50, 0x5, SE)
RVA_DYNINIT(0x00017e70, 0x1a, SE)
RVA_DYNINIT(0x00017ea0, 0x5, S)
RVA_DYNINIT(0x00017ec0, 0x1f, S)
RVA_DYNINIT(0x00017ef0, 0x5, SW)
RVA_DYNINIT(0x00017f10, 0x1f, SW)
RVA_DYNINIT(0x00017f40, 0x5, W)
RVA_DYNINIT(0x00017f60, 0x1f, W)
RVA_DYNINIT(0x00017f90, 0x5, NW)
RVA_DYNINIT(0x00017fb0, 0x17, NW)
RVA_DYNINIT(0x00017fe0, 0x5, None)
RVA_DYNINIT(0x00018000, 0x1a, None)

RVA(0x00018030, 0x56)
CBattlezDlgCustom::CBattlezDlgCustom(CWnd* pParent) : CDialog(IDD, pParent) {}

RVA_COMPGEN(0x000180b0, 0x1e, ??_GCBattlezDlgCustom@@UAEPAXI@Z)

RVA(0x000180e0, 0x23f)
void CBattlezDlgCustom::DoDataExchange(CDataExchange* pDX) {
    CListBox* list = static_cast<CListBox*>(GetDlgItem(IDC_CUSTOM_MAP_LIST));
    if (!pDX->m_bSaveAndValidate) {
        CWaitCursor cursor;
        char buf[0x400];
        _getcwd(buf, sizeof(buf));
        CString glob(buf);
        glob += "\\custom\\*.wwd";
        _finddata_t fd;
        i32 h = _findfirst(glob, &fd);
        RVA_DYNINIT(0x000183b0, 0xa, s_custom)
        DATA(0x00229e44)
        static CString s_custom("custom\\");
        if (h != -1) {
            if (g_gameReg->IsCustomBattlezLevel(s_custom + fd.name)) {
                list->AddString(CString(fd.name));
            }
            while (_findnext(h, &fd) != -1) {
                if (g_gameReg->IsCustomBattlezLevel(s_custom + fd.name)) {
                    list->AddString(CString(fd.name));
                }
            }
        }
        // Retail bug: the search is never closed with _findclose. Every time the dialog opens one
        // more handle stays open.
        list->SetCurSel(0);
    } else {
        i32 sel = list->GetCurSel();
        if (sel == LB_ERR) {
            return;
        }
        list->GetText(sel, m_customName);
        m_customName.MakeUpper();
    }
}

RVA(0x000183d0, 0x6)
DATA_MESSAGE_MAP(0x001e8e98, 0x001e8ea0)
BEGIN_MESSAGE_MAP(CBattlezDlgCustom, CDialog)
    ON_LBN_DBLCLK(IDC_CUSTOM_MAP_LIST, CBattlezDlgCustom::OnDblclkCustomMapList)
END_MESSAGE_MAP()

RVA(0x000183f0, 0x2e)
void CBattlezDlgCustom::OnDblclkCustomMapList() {
    CListBox* list = static_cast<CListBox*>(GetDlgItem(IDC_CUSTOM_MAP_LIST));
    if (list->GetCurSel() != LB_ERR) {
        CDialog::OnOK();
    }
}
