#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/DDrawOffscreenSurface.h>
#include <DibMgr/DibMgr.h>
#include <Enums.h>
#include <Gruntz/Archive.h>
#include <Gruntz/ChatMgr.h>
#include <Gruntz/CheatMgr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Play.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/SaveMgr.h>
#include <Gruntz/SaveSlotCtrlId.h>
#include <Gruntz/StringId.h>
#include <Gruntz/Tools.h>
#include <RectMacros.h>
#include <RegMgr/RegMgr.h>
#include <Wap32/ScreenGeometry.h>
#include <Wwd/PageMgr.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const i32 s_previewBmpBytes = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFO)
                                     + SCREEN_HALF_W_PX * SCREEN_HALF_H_PX * sizeof(RGBTRIPLE);

static const i32 s_noSlotCommand = -1;

DATA(0x00213a9c)
i32 g_focusedSlotCommand = s_noSlotCommand;

DATA(0x0024c814)
CDibMgr* g_pDibMgr;
DATA(0x0024c864)
SaveSlot* g_dialogSaveSlot = NULL;
DATA(0x0024c868)
CDib* g_previewImage = NULL;
DATA(0x0024c86c)
CSaveMgr* g_saveDlgSaveGame = NULL;

RVA(0x000e35f0, 0x77)
BOOL CALLBACK SaveMgr_SaveDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            g_saveDlgSaveGame = g_pGruntzMgr->GetSaveMgr();
            g_focusedSlotCommand = s_noSlotCommand;
            Save_InitDialog(hDlg, g_saveDlgSaveGame);
            return true;

        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hDlg, 0);
                return true;
            }
            if (Save_OnCommand(hDlg, wParam, g_saveDlgSaveGame)) {
                return true;
            }
            break;
    }
    return false;
}

RVA(0x000e3690, 0x2ec)
BOOL CALLBACK SaveMgr_InfoDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_PAINT: {
            HWND imageControl = GetDlgItem(hDlg, IDC_INFO_IMAGE);
            // Retail bug: without a picture nothing is painted and the window stays marked for
            // painting, so Windows sends this message again without end.
            if (g_pDibMgr == NULL || g_previewImage == NULL || imageControl == NULL) {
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
            if (g_dialogSaveSlot == NULL) {
                EndDialog(hDlg, 0);
                return true;
            }
            g_pDibMgr = new CDibMgr;
            if (!g_pDibMgr->Init(g_pGruntzMgr->GetGameApp()->GetInstance(), hDlg, 0)) {
                break;
            }
            Info_InitDialog(hDlg, g_pGruntzMgr->GetSaveMgr(), g_dialogSaveSlot);
            return true;
        case WM_COMMAND:
            if (wParam != IDCANCEL && wParam != IDOK) {
                return false;
            }
            if (g_pDibMgr != NULL) {
                if (g_previewImage != NULL) {
                    g_pDibMgr->RemoveDib(g_previewImage);
                }
                delete g_pDibMgr;
                g_pDibMgr = NULL;
            }
            EndDialog(hDlg, 0);
            return true;
    }
    return false;
}

RVA(0x000e3a40, 0xb0)
BOOL CALLBACK SaveMgr_DeleteDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            if (g_dialogSaveSlot == NULL) {
                EndDialog(hDlg, 0);
                return true;
            }
            SetSaveSlotDialogName(hDlg, g_pGruntzMgr->GetSaveMgr(), g_dialogSaveSlot);
            return true;
        case WM_COMMAND:
            if (wParam == IDCANCEL) {
                EndDialog(hDlg, 0);
                return true;
            }
            if (wParam == IDOK) {
                g_pGruntzMgr->GetSaveMgr()->DeleteSlot(g_dialogSaveSlot);
                g_pGruntzMgr->GetSaveMgr()->Save(NULL, IDS_SAVING_GAME);
                EndDialog(hDlg, 1);
                return true;
            }
            break;
    }
    return false;
}

RVA(0x000e3b20, 0x86)
BOOL CALLBACK SaveMgr_OverwriteDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            if (g_dialogSaveSlot == NULL) {
                EndDialog(hDlg, 0);
                return true;
            }
            SetSaveSlotDialogName(hDlg, g_pGruntzMgr->GetSaveMgr(), g_dialogSaveSlot);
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
BOOL CALLBACK SaveMgr_MsgDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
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
void Save_InitDialog(HWND hDlg, CSaveMgr* saveGame) {
    if (hDlg == NULL || saveGame == NULL) {
        return;
    }
    Save_InitSlot(
        hDlg,
        saveGame->GetSlot(0),
        IDC_SLOT_NAME0,
        IDC_SLOT_SAVE_LOAD0,
        IDC_SLOT_INFO0,
        IDC_SLOT_DELETE0
    );
    Save_InitSlot(
        hDlg,
        saveGame->GetSlot(1),
        IDC_SLOT_NAME1,
        IDC_SLOT_SAVE_LOAD1,
        IDC_SLOT_INFO1,
        IDC_SLOT_DELETE1
    );
    Save_InitSlot(
        hDlg,
        saveGame->GetSlot(2),
        IDC_SLOT_NAME2,
        IDC_SLOT_SAVE_LOAD2,
        IDC_SLOT_INFO2,
        IDC_SLOT_DELETE2
    );
    Save_InitSlot(
        hDlg,
        saveGame->GetSlot(3),
        IDC_SLOT_NAME3,
        IDC_SLOT_SAVE_LOAD3,
        IDC_SLOT_INFO3,
        IDC_SLOT_DELETE3
    );
    Save_InitSlot(
        hDlg,
        saveGame->GetSlot(4),
        IDC_SLOT_NAME4,
        IDC_SLOT_SAVE_LOAD4,
        IDC_SLOT_INFO4,
        IDC_SLOT_DELETE4
    );
    Save_InitSlot(
        hDlg,
        saveGame->GetSlot(5),
        IDC_SLOT_NAME5,
        IDC_SLOT_SAVE_LOAD5,
        IDC_SLOT_INFO5,
        IDC_SLOT_DELETE5
    );
    Save_InitSlot(
        hDlg,
        saveGame->GetSlot(6),
        IDC_SLOT_NAME6,
        IDC_SLOT_SAVE_LOAD6,
        IDC_SLOT_INFO6,
        IDC_SLOT_DELETE6
    );
    Save_InitSlot(
        hDlg,
        saveGame->GetSlot(7),
        IDC_SLOT_NAME7,
        IDC_SLOT_SAVE_LOAD7,
        IDC_SLOT_INFO7,
        IDC_SLOT_DELETE7
    );
    Save_InitSlot(
        hDlg,
        saveGame->GetSlot(8),
        IDC_SLOT_NAME8,
        IDC_SLOT_SAVE_LOAD8,
        IDC_SLOT_INFO8,
        IDC_SLOT_DELETE8
    );
    Save_InitSlot(
        hDlg,
        saveGame->GetSlot(9),
        IDC_SLOT_NAME9,
        IDC_SLOT_SAVE_LOAD9,
        IDC_SLOT_INFO9,
        IDC_SLOT_DELETE9
    );
}

RVA(0x000e3e80, 0x86)
void Save_InitSlot(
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
    EnableWindow(GetDlgItem(hDlg, nameControlId), true);
    EnableWindow(GetDlgItem(hDlg, loadControlId), true);
    EnableWindow(GetDlgItem(hDlg, infoControlId), used);
    EnableWindow(GetDlgItem(hDlg, deleteControlId), used);
}

RVA(0x000e3f40, 0x478)
b32 Save_OnCommand(HWND hDlg, u32 command, CSaveMgr* saveGame) {
    if (command == IDOK) {
        command = g_focusedSlotCommand;
        if (command == s_noSlotCommand) {
            return false;
        }
    }

    if (HIWORD(command) == EN_SETFOCUS) {
        switch (LOWORD(command)) {
            case IDC_SLOT_NAME0:
                g_focusedSlotCommand = IDC_SLOT_SAVE_LOAD0;
                break;
            case IDC_SLOT_NAME1:
                g_focusedSlotCommand = IDC_SLOT_SAVE_LOAD1;
                break;
            case IDC_SLOT_NAME2:
                g_focusedSlotCommand = IDC_SLOT_SAVE_LOAD2;
                break;
            case IDC_SLOT_NAME3:
                g_focusedSlotCommand = IDC_SLOT_SAVE_LOAD3;
                break;
            case IDC_SLOT_NAME4:
                g_focusedSlotCommand = IDC_SLOT_SAVE_LOAD4;
                break;
            case IDC_SLOT_NAME5:
                g_focusedSlotCommand = IDC_SLOT_SAVE_LOAD5;
                break;
            case IDC_SLOT_NAME6:
                g_focusedSlotCommand = IDC_SLOT_SAVE_LOAD6;
                break;
            case IDC_SLOT_NAME7:
                g_focusedSlotCommand = IDC_SLOT_SAVE_LOAD7;
                break;
            case IDC_SLOT_NAME8:
                g_focusedSlotCommand = IDC_SLOT_SAVE_LOAD8;
                break;
            case IDC_SLOT_NAME9:
                g_focusedSlotCommand = IDC_SLOT_SAVE_LOAD9;
                break;
        }
    }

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
        g_pGruntzMgr->DoDialog("GAME_INFO", SaveMgr_InfoDlg, false);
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
        b32 deleted = g_pGruntzMgr->DoDialog("GAME_DELETE", SaveMgr_DeleteDlg, false);
        EnableWindow(hDlg, true);
        if (!deleted) {
            return false;
        }
        Save_InitDialog(hDlg, saveGame);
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
        char name[36];
        GetDlgItemTextA(hDlg, nameControlId, name, 32);
        if (stricmp(name, "(Empty)") == 0) {
            sprintf(name, "Saved Game #%i", slot + 1);
        }
        if (SlotFileExists(saveGame->GetSlot(slot))) {
            g_dialogSaveSlot = saveGame->GetSlot(slot);
            if (g_dialogSaveSlot != NULL) {
                EnableWindow(hDlg, false);
                b32 overwrite =
                    g_pGruntzMgr->DoDialog("GAME_OVERWRITE", SaveMgr_OverwriteDlg, false);
                EnableWindow(hDlg, true);
                if (!overwrite) {
                    return true;
                }
            }
        }
        saveGame->SetSlot(slot, name, g_pGruntzMgr);
        g_pGruntzMgr->FillSaveInfo(saveGame->GetSlot(slot), name);
        EndDialog(hDlg, 1);
        if (!saveGame->Save(saveGame->GetSlot(slot)->m_savePath, IDS_SAVING_GAME)) {
            g_pGruntzMgr->DisplayMessage("ERROR - Cannot Save Game.");
        }
        return true;
    }
    return false;
}

static inline b32 IsTrainingLevel(i32 level) {
    return level > IDX(QUESTLEVEL_AREA_LAST) && level < IDX(QUESTLEVEL_TRAINING_END);
}

RVA(0x000e44e0, 0x2b2)
void Info_InitDialog(HWND hDlg, CSaveMgr* saveGame, SaveSlot* slot) {
    char title[128];
    u8 bmp[s_previewBmpBytes];

    if (hDlg == NULL || saveGame == NULL || slot == NULL) {
        return;
    }

    if (!slot->m_isCustom && !slot->m_isBattlez) {
        i32 level = slot->m_levelId;
        wsprintfA(
            title,
            "Questz: Stage %d of %s",
            IsTrainingLevel(level) ? level - IDX(QUESTLEVEL_AREA_LAST)
                                   : (level - 1) % QUESTLEVEL_PER_AREA + 1,
            IsTrainingLevel(level)
                ? static_cast<const char*>(CString("Training"))
                : static_cast<const char*>(g_strAreaNames[(level - 1) / QUESTLEVEL_PER_AREA])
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
    g_previewImage = g_pDibMgr->AddDib(&bmp[sizeof(BITMAPFILEHEADER)], DIB_DT_BMP);
    SetDlgItemTextA(hDlg, IDC_INFO_TITLE, title);
}

RVA(0x000e4850, 0x29)
void SetSaveSlotDialogName(HWND hDlg, CSaveMgr* saveGame, SaveSlot* slot) {
    if (hDlg && saveGame && slot) {
        SetDlgItemTextA(hDlg, IDC_CONFIRM_NAME, slot->m_name);
    }
}
