#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/LobbyDialogs.h>

#include <Gruntz/Dialogs.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Multi.h>
#include <Gruntz/NetLobby.h>
#include <Gruntz/NetLobbyCtrlId.h>
#include <Gruntz/Utils.h>
#include <Ints.h>
#include <NetMgr/NetMgr.h>
#include <Wap32/Wap32.h>

#include <stdio.h>
#include <string.h>

namespace NetLobby {

    DATA(0x0024557c)
    HWND g_curDlg;
} // namespace NetLobby

DATA(0x002496ac)
CMulti* g_currentMulti;

RVA_DYNINIT(0x000bd7d0, 0xa, g_dropInPlayerName)
RVA_DYNINIT(0x000bd7f0, 0xa, g_dropInPlayerName)
RVA_DYNINIT(0x000bd810, 0xe, g_dropInPlayerName)
RVA_DYNINIT(0x000bd830, 0xa, g_dropInPlayerName)
DATA(0x00249618)
CString g_dropInPlayerName;

RVA(0x000bd850, 0x141)
BOOL CALLBACK Multi_PauseDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    NetLobby::g_curDlg = hDlg;
    if (BlockScreenSaver(hDlg, msg, wParam, lParam)) {
        return true;
    }
    switch (msg) {
        case WM_INITDIALOG:
            NetLobby::g_curDlg = hDlg;
            g_currentMulti = static_cast<CMulti*>(g_gameReg->GetCurrentState());
            Multi_PauseDlg_Init(hDlg, g_currentMulti);
            GetAsyncKeyState(VK_PAUSE);
            return true;
        case WM_COMMAND:
            if (wParam == IDX(IDC_NET_RESUME) || wParam == IDCANCEL) {
                KillTimer(hDlg, NET_DIALOG_TIMER);
                g_currentMulti->BroadcastValueMessage(
                    NETMSG_WAIT_DIALOG_REPLY,
                    IDX(IDC_NET_RESUME),
                    DPSEND_GUARANTEED
                );
                EndDialog(hDlg, IDX(IDC_NET_RESUME));
                return true;
            }
            if (wParam == IDX(IDC_NETCHAT_SEND)) {
                Multi_Dlg_OnSend(hDlg, g_currentMulti);
                return true;
            }
            break;
        case WM_TIMER:
            if (GetAsyncKeyState(VK_PAUSE) & 0x80000001) {
                PostMessageA(hDlg, WM_COMMAND, IDX(IDC_NET_RESUME), 0);
                return true;
            }
            Multi_Dlg_OnTimer(hDlg, g_currentMulti);
            Multi_PauseDlg_UpdateButtons(hDlg, g_currentMulti);
            return true;
    }
    return false;
}

RVA(0x000bda00, 0x3e)
void Multi_PauseDlg_Init(HWND hDlg, CMulti* multi) {
    if (hDlg && multi) {
        Multi_PauseDlg_UpdateButtons(hDlg, multi);
        SetTimer(hDlg, NET_DIALOG_TIMER, 500, NULL);
        g_netMessageEditHwnd = GetDlgItem(hDlg, IDC_NETCHAT_LOG);
    }
}

RVA(0x000bda50, 0x1)
void Multi_PauseDlg_UpdateButtons(HWND, CMulti*) {}

RVA(0x000bda70, 0xda)
BOOL CALLBACK Multi_OptionzDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    NetLobby::g_curDlg = hDlg;
    if (BlockScreenSaver(hDlg, msg, wParam, lParam)) {
        return true;
    }
    switch (msg) {
        case WM_INITDIALOG:
            NetLobby::g_curDlg = hDlg;
            g_currentMulti = static_cast<CMulti*>(g_gameReg->GetCurrentState());
            Multi_OptionzDlg_Init(hDlg, g_currentMulti);
            return true;
        case WM_COMMAND:
            if (wParam == IDX(IDC_NETCHAT_SEND)) {
                Multi_Dlg_OnSend(hDlg, g_currentMulti);
                return true;
            }
            break;
        case WM_TIMER:
            Multi_Dlg_OnTimer(hDlg, g_currentMulti);
            Multi_OptionzDlg_UpdateButtons(hDlg, g_currentMulti);
            if (g_playersInOptionsCount) {
                return true;
            }
            KillTimer(hDlg, NET_DIALOG_TIMER);
            EndDialog(hDlg, IDX(IDC_NET_RESUME));
            return true;
    }
    return false;
}

RVA(0x000bdb90, 0x3e)
void Multi_OptionzDlg_Init(HWND hDlg, CMulti* multi) {
    if (hDlg && multi) {
        Multi_OptionzDlg_UpdateButtons(hDlg, multi);
        SetTimer(hDlg, NET_DIALOG_TIMER, 500, NULL);
        g_netMessageEditHwnd = GetDlgItem(hDlg, IDC_NETCHAT_LOG);
    }
}

RVA(0x000bdbe0, 0x1)
void Multi_OptionzDlg_UpdateButtons(HWND, CMulti*) {}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000bdc00, 0x10c)
BOOL CALLBACK Multi_MenuDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    NetLobby::g_curDlg = hDlg;
    if (BlockScreenSaver(hDlg, msg, wParam, lParam)) {
        return true;
    }
    switch (msg) {
        case WM_INITDIALOG:
            NetLobby::g_curDlg = hDlg;
            g_currentMulti = static_cast<CMulti*>(g_gameReg->GetCurrentState());
            Multi_MenuDlg_Init(hDlg, g_currentMulti);
            return true;
        case WM_COMMAND:
            if (wParam == IDX(IDC_NET_LOBBY_LAUNCH)) {
                KillTimer(hDlg, NET_DIALOG_TIMER);
                EndDialog(hDlg, wParam);
                return true;
            }
            if (wParam == IDX(IDC_NET_ABORT)) {
                KillTimer(hDlg, NET_DIALOG_TIMER);
                EndDialog(hDlg, wParam);
                return true;
            }
            if (wParam == IDX(IDC_NETCHAT_SEND)) {
                Multi_Dlg_OnSend(hDlg, g_currentMulti);
                return true;
            }
            break;
        case WM_TIMER:
            Multi_Dlg_OnTimer(hDlg, g_currentMulti);
            Multi_MenuDlg_UpdateButtons(hDlg, g_currentMulti);
            return true;
    }
    return false;
}

RVA(0x000bdd60, 0x3e)
void Multi_MenuDlg_Init(HWND hDlg, CMulti* multi) {
    if (hDlg && multi) {
        Multi_MenuDlg_UpdateButtons(hDlg, multi);
        SetTimer(hDlg, NET_DIALOG_TIMER, 500, NULL);
        g_netMessageEditHwnd = GetDlgItem(hDlg, IDC_NETCHAT_LOG);
    }
}

RVA(0x000bddb0, 0x1)
void Multi_MenuDlg_UpdateButtons(HWND, CMulti*) {}

RVA(0x000bddd0, 0x193)
BOOL CALLBACK Multi_SyncDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    NetLobby::g_curDlg = hDlg;
    if (BlockScreenSaver(hDlg, msg, wParam, lParam)) {
        return true;
    }
    switch (msg) {
        case WM_INITDIALOG:
            NetLobby::g_curDlg = hDlg;
            g_currentMulti = static_cast<CMulti*>(g_gameReg->GetCurrentState());
            Multi_SyncDlg_Init(hDlg, g_currentMulti);
            return true;
        case WM_COMMAND:
            if (wParam == IDX(IDC_NET_RESTART)) {
                KillTimer(hDlg, NET_DIALOG_TIMER);
                if (g_currentMulti->m_isHost) {
                    g_currentMulti->BroadcastValueMessage(
                        NETMSG_WAIT_DIALOG_REPLY,
                        wParam,
                        DPSEND_GUARANTEED
                    );
                }
                EndDialog(hDlg, IDX(IDC_NET_RESTART));
                return true;
            }
            if (wParam == IDX(IDC_NET_CONTINUE)) {
                KillTimer(hDlg, NET_DIALOG_TIMER);
                if (g_currentMulti->m_isHost) {
                    g_currentMulti->BroadcastValueMessage(
                        NETMSG_WAIT_DIALOG_REPLY,
                        wParam,
                        DPSEND_GUARANTEED
                    );
                }
                EndDialog(hDlg, IDX(IDC_NET_CONTINUE));
                return true;
            }
            if (wParam == IDX(IDC_NET_ABORT)) {
                KillTimer(hDlg, NET_DIALOG_TIMER);
                if (g_currentMulti->m_isHost) {
                    g_currentMulti->BroadcastValueMessage(
                        NETMSG_WAIT_DIALOG_REPLY,
                        wParam,
                        DPSEND_GUARANTEED
                    );
                }
                EndDialog(hDlg, IDX(IDC_NET_ABORT));
                return true;
            }
            if (wParam == IDX(IDC_NETCHAT_SEND)) {
                Multi_Dlg_OnSend(hDlg, g_currentMulti);
                return true;
            }
            break;
        case WM_TIMER:
            Multi_Dlg_OnTimer(hDlg, g_currentMulti);
            Multi_SyncDlg_UpdateButtons(hDlg, g_currentMulti);
            return true;
    }
    return false;
}

RVA(0x000bdfe0, 0x3e)
void Multi_SyncDlg_Init(HWND hDlg, CMulti* multi) {
    if (hDlg && multi) {
        Multi_SyncDlg_UpdateButtons(hDlg, multi);
        SetTimer(hDlg, NET_DIALOG_TIMER, 750, NULL);
        g_netMessageEditHwnd = GetDlgItem(hDlg, IDC_NETCHAT_LOG);
    }
}

RVA(0x000be030, 0x49)
void Multi_SyncDlg_UpdateButtons(HWND hDlg, CMulti* multi) {
    if (hDlg && multi) {
        EnableWindow(GetDlgItem(hDlg, IDX(IDC_NET_RESTART)), multi->m_isHost);
        EnableWindow(GetDlgItem(hDlg, IDX(IDC_NET_CONTINUE)), multi->m_isHost);
    }
}

RVA(0x000be0a0, 0x1c7)
BOOL CALLBACK Multi_DropPlayerDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    NetLobby::g_curDlg = hDlg;
    if (BlockScreenSaver(hDlg, msg, wParam, lParam)) {
        return true;
    }
    switch (msg) {
        case WM_INITDIALOG:
            NetLobby::g_curDlg = hDlg;
            g_currentMulti = static_cast<CMulti*>(g_gameReg->GetCurrentState());
            Multi_DropPlayerDlg_Init(hDlg, g_currentMulti);
            return true;
        case WM_COMMAND:
            if (wParam == IDX(IDC_NET_DROP_PLAYER)) {
                KillTimer(hDlg, NET_DIALOG_TIMER);
                g_currentMulti
                    ->BroadcastValueMessage(NETMSG_WAIT_DIALOG_REPLY, wParam, DPSEND_GUARANTEED);
                EndDialog(hDlg, wParam);
                return true;
            }
            if (wParam == IDX(IDC_NET_CONTINUE)) {
                KillTimer(hDlg, NET_DIALOG_TIMER);
                g_currentMulti
                    ->BroadcastValueMessage(NETMSG_WAIT_DIALOG_REPLY, wParam, DPSEND_GUARANTEED);
                EndDialog(hDlg, wParam);
                return true;
            }
            if (wParam == IDX(IDC_NET_ABORT)) {
                KillTimer(hDlg, NET_DIALOG_TIMER);
                g_currentMulti
                    ->BroadcastValueMessage(NETMSG_WAIT_DIALOG_REPLY, wParam, DPSEND_GUARANTEED);
                EndDialog(hDlg, wParam);
                return true;
            }
            if (wParam == IDX(IDC_NETCHAT_SEND)) {
                Multi_Dlg_OnSend(hDlg, g_currentMulti);
                return true;
            }
            break;
        case WM_TIMER:
            if (g_currentMulti->m_pollAbort) {
                KillTimer(hDlg, NET_DIALOG_TIMER);
                EndDialog(hDlg, IDX(IDC_NET_CONTINUE));
                return true;
            }
            Multi_Dlg_OnTimer(hDlg, g_currentMulti);
            Multi_DropPlayerDlg_UpdateButtons(hDlg, g_currentMulti);
            if (g_currentMulti->Session()->AllActiveLatenciesWithin(10000)) {
                PostMessageA(hDlg, WM_COMMAND, IDX(IDC_NET_CONTINUE), 0);
            }
            return true;
    }
    return false;
}

RVA(0x000be2f0, 0xb9)
void Multi_DropPlayerDlg_Init(HWND hDlg, CMulti* multi) {
    if (hDlg && multi) {
        CString title;
        if (!g_sessionName.IsEmpty()) {
            title.Format("Not Receiving Data From Client: %s", static_cast<LPCTSTR>(g_sessionName));
            SetDlgItemTextA(hDlg, IDC_NET_TITLE, title);
        }
        Multi_DropPlayerDlg_UpdateButtons(hDlg, multi);
        SetTimer(hDlg, NET_DIALOG_TIMER, 750, NULL);
        g_netMessageEditHwnd = GetDlgItem(hDlg, IDC_NETCHAT_LOG);
    }
}

RVA(0x000be3e0, 0x1)
void Multi_DropPlayerDlg_UpdateButtons(HWND, CMulti*) {}

RVA(0x000be400, 0x6c)
void Multi_Dlg_OnSend(HWND hDlg, CMulti* multi) {
    char text[101];
    if (hDlg && multi) {
        HWND edit = GetDlgItem(hDlg, IDC_NETCHAT_INPUT);
        if (edit) {
            if (GetWindowTextA(edit, text, 100) > 0) {
                g_currentMulti
                    ->BroadcastChatLine(text, true, true, GetDlgItem(hDlg, IDC_NETCHAT_LOG));
                SetWindowTextA(edit, "");
            }
        }
    }
}

RVA(0x000be490, 0x84)
void Multi_Dlg_OnTimer(HWND hDlg, CMulti* multi) {
    if (hDlg && multi) {
        NetLobby::g_sessionFlag = 0;
        multi->PollSession();
        if (multi->m_waitDialogReplyReceived) {
            KillTimer(hDlg, NET_DIALOG_TIMER);
            EndDialog(hDlg, multi->m_lastSenderId);
        } else if (g_currentMulti->m_sessionTerminated) {
            KillTimer(hDlg, NET_DIALOG_TIMER);
            multi->ShowNetworkMessage("The game session has been terminated", 0);
            EndDialog(hDlg, IDX(IDC_NET_ABORT));
        } else {
            NetLobby::g_sessionFlag = 0;
        }
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000be550, 0x193)
BOOL CALLBACK Multi_DropInDlg(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    NetLobby::g_curDlg = hDlg;
    if (BlockScreenSaver(hDlg, msg, wParam, lParam)) {
        return true;
    }
    switch (msg) {
        case WM_INITDIALOG:
            NetLobby::g_curDlg = hDlg;
            g_currentMulti = static_cast<CMulti*>(g_gameReg->GetCurrentState());
            Multi_DropInDlg_Init(hDlg, g_currentMulti);
            return true;
        case WM_COMMAND:
            if (wParam == IDX(IDC_NET_DROPIN_ACCEPT)) {
                KillTimer(hDlg, NET_DIALOG_TIMER);
                if (g_currentMulti->m_isHost) {
                    g_currentMulti->BroadcastValueMessage(
                        NETMSG_WAIT_DIALOG_REPLY,
                        wParam,
                        DPSEND_GUARANTEED
                    );
                }
                EndDialog(hDlg, IDX(IDC_NET_DROPIN_ACCEPT));
                return true;
            }
            if (wParam == IDX(IDC_NET_DROPIN_REJECT)) {
                KillTimer(hDlg, NET_DIALOG_TIMER);
                if (g_currentMulti->m_isHost) {
                    g_currentMulti->BroadcastValueMessage(
                        NETMSG_WAIT_DIALOG_REPLY,
                        wParam,
                        DPSEND_GUARANTEED
                    );
                }
                EndDialog(hDlg, IDX(IDC_NET_DROPIN_REJECT));
                return true;
            }
            if (wParam == IDX(IDC_NET_ABORT)) {
                KillTimer(hDlg, NET_DIALOG_TIMER);
                if (g_currentMulti->m_isHost) {
                    g_currentMulti->BroadcastValueMessage(
                        NETMSG_WAIT_DIALOG_REPLY,
                        wParam,
                        DPSEND_GUARANTEED
                    );
                }
                EndDialog(hDlg, IDX(IDC_NET_ABORT));
                return true;
            }
            if (wParam == IDX(IDC_NETCHAT_SEND)) {
                Multi_Dlg_OnSend(hDlg, g_currentMulti);
                return true;
            }
            break;
        case WM_TIMER:
            Multi_Dlg_OnTimer(hDlg, g_currentMulti);
            Multi_DropInDlg_UpdateButtons(hDlg, g_currentMulti);
            return true;
    }
    return false;
}

RVA(0x000be760, 0x82)
void Multi_DropInDlg_Init(HWND hDlg, CMulti* multi) {
    if (hDlg && multi) {
        char title[128];
        if (!g_dropInPlayerName.IsEmpty()) {
            sprintf(
                title,
                "New Player Drop-In Request: %s",
                static_cast<LPCTSTR>(g_dropInPlayerName)
            );
            SetDlgItemTextA(hDlg, IDC_NET_TITLE, title);
        }
        Multi_DropInDlg_UpdateButtons(hDlg, multi);
        SetTimer(hDlg, NET_DIALOG_TIMER, 750, NULL);
        g_netMessageEditHwnd = GetDlgItem(hDlg, IDC_NETCHAT_LOG);
    }
}

RVA(0x000be820, 0x49)
void Multi_DropInDlg_UpdateButtons(HWND hDlg, CMulti* multi) {
    if (hDlg && multi) {
        EnableWindow(GetDlgItem(hDlg, IDX(IDC_NET_DROPIN_ACCEPT)), multi->m_isHost);
        EnableWindow(GetDlgItem(hDlg, IDX(IDC_NET_DROPIN_REJECT)), multi->m_isHost);
    }
}
