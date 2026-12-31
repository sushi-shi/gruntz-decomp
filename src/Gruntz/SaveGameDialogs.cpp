#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DibMgr/DibMgr.h>
#include <Enums.h>
#include <Gruntz/ChainForward.h>
#include <Gruntz/CheatMgr.h>
#include <Gruntz/FontConfig.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GameText.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Play.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/SaveGame.h>
#include <Gruntz/SaveSlotCtrlId.h>
#include <Image/Image.h>
#include <Io/GameSave.h>
#include <RectMacros.h>
#include <RegMgr/RegMgr.h>
#include <Wap32/ScreenGeometry.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const i32 s_previewBmpBytes = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFO)
                                     + SCREEN_HALF_W_PX * SCREEN_HALF_H_PX * sizeof(RGBTRIPLE);

DATA(0x00213a9c)
i32 g_focusedSlotCommand = -1;

DATA(0x0024c814)
CDibMgr* g_previewMgr;
DATA(0x0024c864)
SaveSlot* g_slotState = NULL;
DATA(0x0024c868)
CDib* g_previewImage = NULL;
DATA(0x0024c86c)
CSaveGame* g_saveDlgSaveGame = NULL;

RVA(0x000e35f0, 0x77)
BOOL CALLBACK SaveGameDialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            g_saveDlgSaveGame = g_gameReg->GetSaveGame();
            g_focusedSlotCommand = -1;
            FillSaveDialog(hDlg, g_saveDlgSaveGame);
            return true;

        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hDlg, 0);
                return true;
            }
            if (SaveGameCommand(hDlg, wParam, g_saveDlgSaveGame)) {
                return true;
            }
            break;
    }
    return false;
}

RVA(0x000e3690, 0x2ec)
BOOL CALLBACK LevelPreviewDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_PAINT: {
            HWND imageControl = GetDlgItem(hDlg, CTRL_SAVESLOT_PREVIEW_IMAGE);
            if (g_previewMgr == NULL || g_previewImage == NULL || imageControl == NULL) {
                return true;
            }
            RECT rect;
            GetWindowRect(imageControl, &rect);
            POINT pt;
            SET_POINT_COMPONENTS(pt, rect.left, rect.top);
            ScreenToClient(hDlg, &pt);
            i32 x = pt.x;
            i32 y = pt.y;
            i32 width = rect.right - rect.left - 1;
            i32 height = rect.bottom - rect.top - 1;
            if (width >= SCREEN_HALF_W_PX) {
                x += (width - SCREEN_HALF_W_PX) / 2;
                width = SCREEN_HALF_W_PX;
            }
            if (height >= SCREEN_HALF_H_PX) {
                y += (height - SCREEN_HALF_H_PX) / 2;
                height = SCREEN_HALF_H_PX;
            }
            PAINTSTRUCT ps;
            BeginPaint(hDlg, &ps);
            HDC hdc = ps.hdc;
            SetStretchBltMode(hdc, COLORONCOLOR);
            g_previewImage->Blt(hdc, x, y, width, height);
            EndPaint(hDlg, &ps);
            return true;
        }
        case WM_INITDIALOG:
            if (g_slotState == NULL) {
                EndDialog(hDlg, 0);
                return true;
            }
            g_previewMgr = new CDibMgr;
            if (!g_previewMgr->Init(g_gameReg->m_owner->m_hInstance, hDlg, 0)) {
                break;
            }
            FillGameInfoDialog(hDlg, g_gameReg->GetSaveGame(), g_slotState);
            return true;
        case WM_COMMAND:
            if (wParam != IDCANCEL && wParam != IDOK) {
                return false;
            }
            if (g_previewMgr != NULL) {
                if (g_previewImage != NULL) {
                    g_previewMgr->RemoveDib(g_previewImage);
                }
                delete g_previewMgr;
                g_previewMgr = NULL;
            }
            EndDialog(hDlg, 0);
            return true;
    }
    return false;
}

RVA(0x000e3a40, 0xb0)
BOOL CALLBACK DeleteSaveDialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            if (g_slotState == NULL) {
                EndDialog(hDlg, 0);
                return true;
            }
            SetSaveSlotDialogName(hDlg, g_gameReg->GetSaveGame(), g_slotState);
            return true;
        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hDlg, 0);
                return true;
            }
            if (wParam == IDOK) {
                g_gameReg->GetSaveGame()->DeleteSlot(g_slotState);
                g_gameReg->GetSaveGame()->Save(NULL, IDS_SAVING_GAME);
                EndDialog(hDlg, 1);
                return true;
            }
            break;
    }
    return false;
}

RVA(0x000e3b20, 0x86)
BOOL CALLBACK OverwriteSaveDialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            if (g_slotState == NULL) {
                EndDialog(hDlg, 0);
                return true;
            }
            SetSaveSlotDialogName(hDlg, g_gameReg->GetSaveGame(), g_slotState);
            return true;
        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hDlg, 0);
                return true;
            }
            if (wParam == IDOK) {
                EndDialog(hDlg, wParam);
                return true;
            }
            break;
    }
    return false;
}

RVA(0x000e3be0, 0x52)
BOOL CALLBACK OkCancelDialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            return true;
        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hDlg, 0);
                return true;
            }
            if (wParam == IDOK) {
                EndDialog(hDlg, 1);
                return true;
            }
            break;
    }
    return false;
}

RVA(0x000e3c60, 0x1a3)
void FillSaveDialog(HWND hDlg, CSaveGame* saveGame) {
    if (hDlg == NULL || saveGame == NULL) {
        return;
    }
    LabelSaveSlot(
        hDlg,
        saveGame->GetSlot(0),
        CTRL_SAVEDLG_SLOT0,
        CTRL_SAVESLOT_LOAD0,
        CTRL_SAVESLOT_INFO0,
        CTRL_SAVESLOT_DELETE0
    );
    LabelSaveSlot(
        hDlg,
        saveGame->GetSlot(1),
        CTRL_SAVEDLG_SLOT1,
        CTRL_SAVESLOT_LOAD1,
        CTRL_SAVESLOT_INFO1,
        CTRL_SAVESLOT_DELETE1
    );
    LabelSaveSlot(
        hDlg,
        saveGame->GetSlot(2),
        CTRL_SAVEDLG_SLOT2,
        CTRL_SAVESLOT_LOAD2,
        CTRL_SAVESLOT_INFO2,
        CTRL_SAVESLOT_DELETE2
    );
    LabelSaveSlot(
        hDlg,
        saveGame->GetSlot(3),
        CTRL_SAVEDLG_SLOT3,
        CTRL_SAVESLOT_LOAD3,
        CTRL_SAVESLOT_INFO3,
        CTRL_SAVESLOT_DELETE3
    );
    LabelSaveSlot(
        hDlg,
        saveGame->GetSlot(4),
        CTRL_SAVEDLG_SLOT4,
        CTRL_SAVESLOT_LOAD4,
        CTRL_SAVESLOT_INFO4,
        CTRL_SAVESLOT_DELETE4
    );
    LabelSaveSlot(
        hDlg,
        saveGame->GetSlot(5),
        CTRL_SAVEDLG_SLOT5,
        CTRL_SAVESLOT_LOAD5,
        CTRL_SAVESLOT_INFO5,
        CTRL_SAVESLOT_DELETE5
    );
    LabelSaveSlot(
        hDlg,
        saveGame->GetSlot(6),
        CTRL_SAVEDLG_SLOT6,
        CTRL_SAVESLOT_LOAD6,
        CTRL_SAVESLOT_INFO6,
        CTRL_SAVESLOT_DELETE6
    );
    LabelSaveSlot(
        hDlg,
        saveGame->GetSlot(7),
        CTRL_SAVEDLG_SLOT7,
        CTRL_SAVESLOT_LOAD7,
        CTRL_SAVESLOT_INFO7,
        CTRL_SAVESLOT_DELETE7
    );
    LabelSaveSlot(
        hDlg,
        saveGame->GetSlot(8),
        CTRL_SAVEDLG_SLOT8,
        CTRL_SAVESLOT_LOAD8,
        CTRL_SAVESLOT_INFO8,
        CTRL_SAVESLOT_DELETE8
    );
    LabelSaveSlot(
        hDlg,
        saveGame->GetSlot(9),
        CTRL_SAVEDLG_SLOT9,
        CTRL_SAVESLOT_LOAD9,
        CTRL_SAVESLOT_INFO9,
        CTRL_SAVESLOT_DELETE9
    );
}

RVA(0x000e3e80, 0x86)
void LabelSaveSlot(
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
    EnableWindow(GetDlgItem(hDlg, nameControlId), true);
    EnableWindow(GetDlgItem(hDlg, loadControlId), true);
    EnableWindow(GetDlgItem(hDlg, infoControlId), used);
    EnableWindow(GetDlgItem(hDlg, deleteControlId), used);
}

RVA(0x000e3f40, 0x478)
b32 SaveGameCommand(HWND hDlg, i32 command, CSaveGame* saveGame) {
    if (command == IDOK) {
        command = g_focusedSlotCommand;
        if (command == -1) {
            return false;
        }
    }

    if (HIWORD(command) == EN_SETFOCUS) {
        switch (LOWORD(command)) {
            case CTRL_SAVEDLG_SLOT0:
                g_focusedSlotCommand = CTRL_SAVESLOT_LOAD0;
                break;
            case CTRL_SAVEDLG_SLOT1:
                g_focusedSlotCommand = CTRL_SAVESLOT_LOAD1;
                break;
            case CTRL_SAVEDLG_SLOT2:
                g_focusedSlotCommand = CTRL_SAVESLOT_LOAD2;
                break;
            case CTRL_SAVEDLG_SLOT3:
                g_focusedSlotCommand = CTRL_SAVESLOT_LOAD3;
                break;
            case CTRL_SAVEDLG_SLOT4:
                g_focusedSlotCommand = CTRL_SAVESLOT_LOAD4;
                break;
            case CTRL_SAVEDLG_SLOT5:
                g_focusedSlotCommand = CTRL_SAVESLOT_LOAD5;
                break;
            case CTRL_SAVEDLG_SLOT6:
                g_focusedSlotCommand = CTRL_SAVESLOT_LOAD6;
                break;
            case CTRL_SAVEDLG_SLOT7:
                g_focusedSlotCommand = CTRL_SAVESLOT_LOAD7;
                break;
            case CTRL_SAVEDLG_SLOT8:
                g_focusedSlotCommand = CTRL_SAVESLOT_LOAD8;
                break;
            case CTRL_SAVEDLG_SLOT9:
                g_focusedSlotCommand = CTRL_SAVESLOT_LOAD9;
                break;
        }
    }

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
        FillSaveDialog(hDlg, saveGame);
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
        char name[0x24];
        GetDlgItemTextA(hDlg, nameControlId, name, 0x20);
        if (stricmp(name, "(Empty)") == 0) {
            sprintf(name, "Saved Game #%i", slot + 1);
        }
        if (TempFileExists(saveGame->GetSlot(slot))) {
            g_slotState = saveGame->GetSlot(slot);
            if (g_slotState != NULL) {
                EnableWindow(hDlg, false);
                b32 overwrite =
                    g_gameReg->RunModalDialog("GAME_OVERWRITE", OverwriteSaveDialogProc, false);
                EnableWindow(hDlg, true);
                if (!overwrite) {
                    return true;
                }
            }
        }
        saveGame->InitializeNamedSlotAt(slot, name, g_gameReg);
        g_gameReg->FillSaveInfo(saveGame->GetSlot(slot), name);
        EndDialog(hDlg, 1);
        if (!saveGame->Save(saveGame->GetSlot(slot)->m_savePath, IDS_SAVING_GAME)) {
            g_gameReg->ShowModalMessage("ERROR - Cannot Save Game.");
        }
        return true;
    }
    return false;
}

RVA(0x000e44e0, 0x2b2)
void FillGameInfoDialog(HWND hDlg, CSaveGame* saveGame, SaveSlot* slot) {
    char title[0x80];
    u8 bmp[s_previewBmpBytes];

    if (!hDlg) {
        return;
    }
    if (!saveGame) {
        return;
    }
    if (!slot) {
        return;
    }

    if (!slot->m_isCustom && !slot->m_isBattlez) {
        i32 level = slot->m_levelId;
        wsprintfA(
            title,
            "Questz: Stage %d of %s",
            (level > IDX(QUESTLEVEL_LAST) && level < IDX(QUESTLEVEL_TRAINING_END))
                ? level - IDX(QUESTLEVEL_LAST)
                : (level - 1) % QUESTLEVEL_PER_AREA + 1,
            (level > IDX(QUESTLEVEL_LAST) && level < IDX(QUESTLEVEL_TRAINING_END))
                ? static_cast<const char*>(CString("Training"))
                : static_cast<const char*>(g_areaNames[(level - 1) / QUESTLEVEL_PER_AREA])
        );
    } else if (slot->m_isBattlez && !slot->m_isCustom) {
        wsprintfA(title, "Battlez: %s", slot->m_levelName);
    } else {
        char* fileName = strrchr(slot->m_levelName, '\\');
        if (fileName != NULL) {
            if (slot->m_isBattlez) {
                wsprintfA(title, "Custom Battlez Level: ");
            } else {
                wsprintfA(title, "Custom Questz Level: ");
            }
            strcat(title, fileName + 1);
            char* extension = strchr(title, '.');
            if (extension != NULL) {
                *extension = 0;
            }
        } else {
            if (slot->m_isBattlez) {
                wsprintfA(title, "Custom Battlez Level");
            } else {
                wsprintfA(title, "Custom Questz Level");
            }
        }
    }

    CFile file;
    if (!file.Open(slot->m_savePath, CFile::typeBinary | CFile::modeRead, NULL)) {
        g_previewImage = NULL;
        return;
    }

    file.Seek(-s_previewBmpBytes, CFile::end);
    if (file.Read(bmp, sizeof(bmp)) != sizeof(bmp)) {
        g_previewImage = NULL;
        file.Close();
        return;
    }

    file.Close();
    g_previewImage = g_previewMgr->AddDib(&bmp[sizeof(BITMAPFILEHEADER)], DIB_DT_BMP);
    SetDlgItemTextA(hDlg, CTRL_SAVESLOT_PREVIEW_TITLE, title);
}

RVA(0x000e4850, 0x29)
void SetSaveSlotDialogName(HWND hDlg, CSaveGame* saveGame, SaveSlot* slot) {
    if (hDlg && saveGame && slot) {
        SetDlgItemTextA(hDlg, CTRL_SAVESLOT_NAME, slot->m_name);
    }
}
