#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/LoadGameDialog.h>

#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Play.h>
#include <Gruntz/SaveMgr.h>
#include <Gruntz/SaveSlotCtrlId.h>

DATA(0x00245ca4)
static CSaveMgr* s_loadDlgSaveGame = NULL;

RVA(0x0009dff0, 0x8c)
BOOL CALLBACK SaveMgr_LoadDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            s_loadDlgSaveGame = g_gameReg->GetSaveMgr();
            Load_InitDialog(hDlg, s_loadDlgSaveGame);
            return true;

        case WM_COMMAND:
            if (wParam == IDCANCEL || wParam == IDOK) {
                CPlay* play = g_gameReg->FindPlayState();
                if (play) {
                    play->m_stepCountdown = 2;
                }
                EndDialog(hDlg, 0);
                return true;
            }
            if (Load_OnCommand(hDlg, wParam, s_loadDlgSaveGame)) {
                return true;
            }
            break;
    }
    return false;
}

RVA(0x0009e0b0, 0x1a3)
void Load_InitDialog(HWND hDlg, CSaveMgr* saveGame) {
    if (hDlg == NULL || saveGame == NULL) {
        return;
    }
    Load_InitSlot(
        hDlg,
        saveGame->GetSlot(0),
        IDC_SLOT_NAME0,
        IDC_SLOT_SAVE_LOAD0,
        IDC_SLOT_INFO0,
        IDC_SLOT_DELETE0
    );
    Load_InitSlot(
        hDlg,
        saveGame->GetSlot(1),
        IDC_SLOT_NAME1,
        IDC_SLOT_SAVE_LOAD1,
        IDC_SLOT_INFO1,
        IDC_SLOT_DELETE1
    );
    Load_InitSlot(
        hDlg,
        saveGame->GetSlot(2),
        IDC_SLOT_NAME2,
        IDC_SLOT_SAVE_LOAD2,
        IDC_SLOT_INFO2,
        IDC_SLOT_DELETE2
    );
    Load_InitSlot(
        hDlg,
        saveGame->GetSlot(3),
        IDC_SLOT_NAME3,
        IDC_SLOT_SAVE_LOAD3,
        IDC_SLOT_INFO3,
        IDC_SLOT_DELETE3
    );
    Load_InitSlot(
        hDlg,
        saveGame->GetSlot(4),
        IDC_SLOT_NAME4,
        IDC_SLOT_SAVE_LOAD4,
        IDC_SLOT_INFO4,
        IDC_SLOT_DELETE4
    );
    Load_InitSlot(
        hDlg,
        saveGame->GetSlot(5),
        IDC_SLOT_NAME5,
        IDC_SLOT_SAVE_LOAD5,
        IDC_SLOT_INFO5,
        IDC_SLOT_DELETE5
    );
    Load_InitSlot(
        hDlg,
        saveGame->GetSlot(6),
        IDC_SLOT_NAME6,
        IDC_SLOT_SAVE_LOAD6,
        IDC_SLOT_INFO6,
        IDC_SLOT_DELETE6
    );
    Load_InitSlot(
        hDlg,
        saveGame->GetSlot(7),
        IDC_SLOT_NAME7,
        IDC_SLOT_SAVE_LOAD7,
        IDC_SLOT_INFO7,
        IDC_SLOT_DELETE7
    );
    Load_InitSlot(
        hDlg,
        saveGame->GetSlot(8),
        IDC_SLOT_NAME8,
        IDC_SLOT_SAVE_LOAD8,
        IDC_SLOT_INFO8,
        IDC_SLOT_DELETE8
    );
    Load_InitSlot(
        hDlg,
        saveGame->GetSlot(9),
        IDC_SLOT_NAME9,
        IDC_SLOT_SAVE_LOAD9,
        IDC_SLOT_INFO9,
        IDC_SLOT_DELETE9
    );
}

RVA(0x0009e2d0, 0x84)
void Load_InitSlot(
    HWND hDlg,
    SaveSlot* slot,
    i32 nameControlId,
    i32 loadControlId,
    i32 infoControlId,
    i32 deleteControlId
) {
    b32 used;
    if (SlotFileExists(slot)) {
        SetDlgItemTextA(hDlg, nameControlId, slot->m_name);
        used = true;
    } else {
        SetDlgItemTextA(hDlg, nameControlId, "(Empty)");
        used = false;
    }
    EnableWindow(GetDlgItem(hDlg, nameControlId), used);
    EnableWindow(GetDlgItem(hDlg, loadControlId), used);
    EnableWindow(GetDlgItem(hDlg, infoControlId), used);
    EnableWindow(GetDlgItem(hDlg, deleteControlId), used);
}

RVA(0x0009e390, 0x2bc)
b32 Load_OnCommand(HWND hDlg, u32 command, CSaveMgr* saveGame) {
    i32 info = -1;
    switch (command) {
        case IDC_SLOT_INFO0:
            info = 0;
            break;
        case IDC_SLOT_INFO1:
            info = 1;
            break;
        case IDC_SLOT_INFO2:
            info = 2;
            break;
        case IDC_SLOT_INFO3:
            info = 3;
            break;
        case IDC_SLOT_INFO4:
            info = 4;
            break;
        case IDC_SLOT_INFO5:
            info = 5;
            break;
        case IDC_SLOT_INFO6:
            info = 6;
            break;
        case IDC_SLOT_INFO7:
            info = 7;
            break;
        case IDC_SLOT_INFO8:
            info = 8;
            break;
        case IDC_SLOT_INFO9:
            info = 9;
            break;
    }
    if (info != -1) {
        g_dialogSaveSlot = saveGame->GetSlot(info);
        if (g_dialogSaveSlot == NULL) {
            return false;
        }
        EnableWindow(hDlg, false);
        g_gameReg->DoDialog("GAME_INFO", SaveMgr_InfoDlg, false);
        EnableWindow(hDlg, true);
        return false;
    }

    i32 del = -1;
    switch (command) {
        case IDC_SLOT_DELETE0:
            del = 0;
            break;
        case IDC_SLOT_DELETE1:
            del = 1;
            break;
        case IDC_SLOT_DELETE2:
            del = 2;
            break;
        case IDC_SLOT_DELETE3:
            del = 3;
            break;
        case IDC_SLOT_DELETE4:
            del = 4;
            break;
        case IDC_SLOT_DELETE5:
            del = 5;
            break;
        case IDC_SLOT_DELETE6:
            del = 6;
            break;
        case IDC_SLOT_DELETE7:
            del = 7;
            break;
        case IDC_SLOT_DELETE8:
            del = 8;
            break;
        case IDC_SLOT_DELETE9:
            del = 9;
            break;
    }
    if (del != -1) {
        g_dialogSaveSlot = saveGame->GetSlot(del);
        if (g_dialogSaveSlot == NULL) {
            return false;
        }
        EnableWindow(hDlg, false);
        b32 deleted = g_gameReg->DoDialog("GAME_DELETE", SaveMgr_DeleteDlg, false);
        EnableWindow(hDlg, true);
        if (!deleted) {
            return false;
        }
        Load_InitDialog(hDlg, saveGame);
        return false;
    }

    i32 slot = -1;
    i32 nameControlId;
    switch (command) {
        case IDC_SLOT_SAVE_LOAD0:
            slot = 0;
            nameControlId = IDC_SLOT_NAME0;
            break;
        case IDC_SLOT_SAVE_LOAD1:
            slot = 1;
            nameControlId = IDC_SLOT_NAME1;
            break;
        case IDC_SLOT_SAVE_LOAD2:
            slot = 2;
            nameControlId = IDC_SLOT_NAME2;
            break;
        case IDC_SLOT_SAVE_LOAD3:
            slot = 3;
            nameControlId = IDC_SLOT_NAME3;
            break;
        case IDC_SLOT_SAVE_LOAD4:
            slot = 4;
            nameControlId = IDC_SLOT_NAME4;
            break;
        case IDC_SLOT_SAVE_LOAD5:
            slot = 5;
            nameControlId = IDC_SLOT_NAME5;
            break;
        case IDC_SLOT_SAVE_LOAD6:
            slot = 6;
            nameControlId = IDC_SLOT_NAME6;
            break;
        case IDC_SLOT_SAVE_LOAD7:
            slot = 7;
            nameControlId = IDC_SLOT_NAME7;
            break;
        case IDC_SLOT_SAVE_LOAD8:
            slot = 8;
            nameControlId = IDC_SLOT_NAME8;
            break;
        case IDC_SLOT_SAVE_LOAD9:
            slot = 9;
            nameControlId = IDC_SLOT_NAME9;
            break;
        default:
            return false;
    }
    if (slot != -1) {
        SaveSlot* saveSlot = saveGame->GetSlot(slot);
        if (saveSlot == NULL) {
            return false;
        }
        EnableWindow(hDlg, false);
        b32 valid = saveGame->VerifySlot(saveSlot);
        EnableWindow(hDlg, true);
        if (!valid) {
            return true;
        }
        g_gameReg->SetSaveSlot(saveSlot);
        PostMessageA(
            g_gameReg->GetGameWindow()->GetHwnd(),
            WM_COMMAND,
            IDX(CMD_LOAD_SAVED_GAME),
            0
        );
        EndDialog(hDlg, 1);
        return true;
    }
    return false;
}
