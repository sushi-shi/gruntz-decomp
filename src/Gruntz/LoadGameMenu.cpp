#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/LoadGameMenu.h>

#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Play.h>
#include <Gruntz/SaveGame.h>
#include <Gruntz/SaveSlotCtrlId.h>

DATA(0x00245ca4)
static CSaveGame* s_loadDlgSaveGame = NULL;

RVA(0x0009dff0, 0x8c)
BOOL CALLBACK GruntzLoadGameDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            s_loadDlgSaveGame = g_gameReg->GetSaveGame();
            FillLoadDialog(hDlg, s_loadDlgSaveGame);
            return true;

        case WM_COMMAND:
            if (wParam == IDCANCEL || wParam == IDOK) {
                CPlay* play = g_gameReg->PickPlayOrPausedState();
                if (play) {
                    play->m_stepCountdown = 2;
                }
                EndDialog(hDlg, 0);
                return true;
            }
            if (LoadGameCommand(hDlg, wParam, s_loadDlgSaveGame)) {
                return true;
            }
            break;
    }
    return false;
}

RVA(0x0009e0b0, 0x1a3)
void FillLoadDialog(HWND hDlg, CSaveGame* saveGame) {
    if (hDlg == NULL || saveGame == NULL) {
        return;
    }
    LabelLoadSlot(
        hDlg,
        saveGame->GetSlot(0),
        CTRL_SAVEDLG_SLOT0,
        CTRL_SAVESLOT_LOAD0,
        CTRL_SAVESLOT_INFO0,
        CTRL_SAVESLOT_DELETE0
    );
    LabelLoadSlot(
        hDlg,
        saveGame->GetSlot(1),
        CTRL_SAVEDLG_SLOT1,
        CTRL_SAVESLOT_LOAD1,
        CTRL_SAVESLOT_INFO1,
        CTRL_SAVESLOT_DELETE1
    );
    LabelLoadSlot(
        hDlg,
        saveGame->GetSlot(2),
        CTRL_SAVEDLG_SLOT2,
        CTRL_SAVESLOT_LOAD2,
        CTRL_SAVESLOT_INFO2,
        CTRL_SAVESLOT_DELETE2
    );
    LabelLoadSlot(
        hDlg,
        saveGame->GetSlot(3),
        CTRL_SAVEDLG_SLOT3,
        CTRL_SAVESLOT_LOAD3,
        CTRL_SAVESLOT_INFO3,
        CTRL_SAVESLOT_DELETE3
    );
    LabelLoadSlot(
        hDlg,
        saveGame->GetSlot(4),
        CTRL_SAVEDLG_SLOT4,
        CTRL_SAVESLOT_LOAD4,
        CTRL_SAVESLOT_INFO4,
        CTRL_SAVESLOT_DELETE4
    );
    LabelLoadSlot(
        hDlg,
        saveGame->GetSlot(5),
        CTRL_SAVEDLG_SLOT5,
        CTRL_SAVESLOT_LOAD5,
        CTRL_SAVESLOT_INFO5,
        CTRL_SAVESLOT_DELETE5
    );
    LabelLoadSlot(
        hDlg,
        saveGame->GetSlot(6),
        CTRL_SAVEDLG_SLOT6,
        CTRL_SAVESLOT_LOAD6,
        CTRL_SAVESLOT_INFO6,
        CTRL_SAVESLOT_DELETE6
    );
    LabelLoadSlot(
        hDlg,
        saveGame->GetSlot(7),
        CTRL_SAVEDLG_SLOT7,
        CTRL_SAVESLOT_LOAD7,
        CTRL_SAVESLOT_INFO7,
        CTRL_SAVESLOT_DELETE7
    );
    LabelLoadSlot(
        hDlg,
        saveGame->GetSlot(8),
        CTRL_SAVEDLG_SLOT8,
        CTRL_SAVESLOT_LOAD8,
        CTRL_SAVESLOT_INFO8,
        CTRL_SAVESLOT_DELETE8
    );
    LabelLoadSlot(
        hDlg,
        saveGame->GetSlot(9),
        CTRL_SAVEDLG_SLOT9,
        CTRL_SAVESLOT_LOAD9,
        CTRL_SAVESLOT_INFO9,
        CTRL_SAVESLOT_DELETE9
    );
}

RVA(0x0009e2d0, 0x84)
void LabelLoadSlot(
    HWND hDlg,
    SaveSlot* slot,
    i32 nameControlId,
    i32 loadControlId,
    i32 infoControlId,
    i32 deleteControlId
) {
    b32 used;
    if (TempFileExists(slot)) {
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
b32 LoadGameCommand(HWND hDlg, i32 command, CSaveGame* saveGame) {
    i32 info = -1;
    switch (command) {
        case CTRL_SAVESLOT_INFO0:
            info = 0;
            break;
        case CTRL_SAVESLOT_INFO1:
            info = 1;
            break;
        case CTRL_SAVESLOT_INFO2:
            info = 2;
            break;
        case CTRL_SAVESLOT_INFO3:
            info = 3;
            break;
        case CTRL_SAVESLOT_INFO4:
            info = 4;
            break;
        case CTRL_SAVESLOT_INFO5:
            info = 5;
            break;
        case CTRL_SAVESLOT_INFO6:
            info = 6;
            break;
        case CTRL_SAVESLOT_INFO7:
            info = 7;
            break;
        case CTRL_SAVESLOT_INFO8:
            info = 8;
            break;
        case CTRL_SAVESLOT_INFO9:
            info = 9;
            break;
    }
    if (info != -1) {
        g_slotState = saveGame->GetSlot(info);
        if (g_slotState == NULL) {
            return false;
        }
        EnableWindow(hDlg, false);
        g_gameReg->RunModalDialog("GAME_INFO", LevelPreviewDlgProc, false);
        EnableWindow(hDlg, true);
        return false;
    }

    i32 del = -1;
    switch (command) {
        case CTRL_SAVESLOT_DELETE0:
            del = 0;
            break;
        case CTRL_SAVESLOT_DELETE1:
            del = 1;
            break;
        case CTRL_SAVESLOT_DELETE2:
            del = 2;
            break;
        case CTRL_SAVESLOT_DELETE3:
            del = 3;
            break;
        case CTRL_SAVESLOT_DELETE4:
            del = 4;
            break;
        case CTRL_SAVESLOT_DELETE5:
            del = 5;
            break;
        case CTRL_SAVESLOT_DELETE6:
            del = 6;
            break;
        case CTRL_SAVESLOT_DELETE7:
            del = 7;
            break;
        case CTRL_SAVESLOT_DELETE8:
            del = 8;
            break;
        case CTRL_SAVESLOT_DELETE9:
            del = 9;
            break;
    }
    if (del != -1) {
        g_slotState = saveGame->GetSlot(del);
        if (g_slotState == NULL) {
            return false;
        }
        EnableWindow(hDlg, false);
        b32 deleted = g_gameReg->RunModalDialog("GAME_DELETE", DeleteSaveDialogProc, false);
        EnableWindow(hDlg, true);
        if (!deleted) {
            return false;
        }
        FillLoadDialog(hDlg, saveGame);
        return false;
    }

    i32 slot = -1;
    i32 nameControlId;
    switch (command) {
        case CTRL_SAVESLOT_LOAD0:
            slot = 0;
            nameControlId = CTRL_SAVEDLG_SLOT0;
            break;
        case CTRL_SAVESLOT_LOAD1:
            slot = 1;
            nameControlId = CTRL_SAVEDLG_SLOT1;
            break;
        case CTRL_SAVESLOT_LOAD2:
            slot = 2;
            nameControlId = CTRL_SAVEDLG_SLOT2;
            break;
        case CTRL_SAVESLOT_LOAD3:
            slot = 3;
            nameControlId = CTRL_SAVEDLG_SLOT3;
            break;
        case CTRL_SAVESLOT_LOAD4:
            slot = 4;
            nameControlId = CTRL_SAVEDLG_SLOT4;
            break;
        case CTRL_SAVESLOT_LOAD5:
            slot = 5;
            nameControlId = CTRL_SAVEDLG_SLOT5;
            break;
        case CTRL_SAVESLOT_LOAD6:
            slot = 6;
            nameControlId = CTRL_SAVEDLG_SLOT6;
            break;
        case CTRL_SAVESLOT_LOAD7:
            slot = 7;
            nameControlId = CTRL_SAVEDLG_SLOT7;
            break;
        case CTRL_SAVESLOT_LOAD8:
            slot = 8;
            nameControlId = CTRL_SAVEDLG_SLOT8;
            break;
        case CTRL_SAVESLOT_LOAD9:
            slot = 9;
            nameControlId = CTRL_SAVEDLG_SLOT9;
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
