#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GruntzWnd.h>

#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/NetLobby.h>
#include <MidiMgr/MidiMgr.h>
#include <Wap32/Wap32.h>

#include <mmsystem.h>
#include <stddef.h>

RVA(0x00094640, 0x12)
CGruntzWnd::CGruntzWnd() {}

RVA_COMPGEN(0x00094670, 0x1e, ??_GCGruntzWnd@@UAEPAXI@Z)

RVA(0x000946a0, 0x5f)
CGruntzWnd::~CGruntzWnd() {
    Term();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00094720, 0x18)
b32 CGruntzWnd::CreateAndShow(CREATESTRUCTA* params, CGameApp* owner) {
    if (!CGameWnd::CreateAndShow(params, owner)) {
        return false;
    }
    return true;
}

RVA(0x00094750, 0x5)
void CGruntzWnd::Term() {
    CGameWnd::Destroy();
}

RVA(0x00094770, 0x5)
b32 CGruntzWnd::OnCommand(u16, u32, long) {
    return false;
}

RVA(0x00094790, 0xcd)
b32 CGruntzWnd::OnMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return true;
        case WM_SYSCOMMAND: {
            if (wParam == SC_KEYMENU) {
                return true;
            }
            UINT command = wParam & 0xfff0;
            if ((command == SC_SCREENSAVE || command == SC_MONITORPOWER) && !IsIconic(m_hwnd)) {
                return true;
            }
            if (IsIconic(m_hwnd) && NetLobby::g_curDlg != NULL) {
                SendMessageA(NetLobby::g_curDlg, WM_SYSCOMMAND, wParam, lParam);
            }
            break;
        }
        case MM_MCINOTIFY: {
            CGruntzMgr* mgr = GameMgr();
            if (mgr == NULL) {
                return true;
            }
            if (mgr->GetMidiManager() == NULL) {
                return true;
            }
            mgr->GetMidiManager()->HandleMciNotify(wParam, lParam);
            if (wParam == MCI_NOTIFY_SUCCESSFUL) {
                GameMgr()->RefreshGameClock();
            }
            return true;
        }
    }
    return false;
}

RVA(0x000948a0, 0x21)
b32 CGruntzWnd::OnChar(WPARAM charCode, LPARAM keyData) {
    CGruntzMgr* mgr = GameMgr();
    if (!mgr) {
        return false;
    }
    return mgr->OnChar(charCode, keyData);
}

RVA(0x000948e0, 0x21)
b32 CGruntzWnd::OnKeyDown(WPARAM virtualKey, LPARAM keyData) {
    CGruntzMgr* mgr = GameMgr();
    if (!mgr) {
        return false;
    }
    return mgr->OnKeyDown(virtualKey, keyData);
}

RVA(0x00094920, 0x21)
b32 CGruntzWnd::OnKeyUp(WPARAM virtualKey, LPARAM keyData) {
    CGruntzMgr* mgr = GameMgr();
    if (!mgr) {
        return false;
    }
    return mgr->OnKeyUp(virtualKey, keyData);
}

RVA(0x00094960, 0x26)
b32 CGruntzWnd::OnLButtonDown(u16 keyFlags, i32 x, i32 y) {
    CGruntzMgr* mgr = GameMgr();
    if (!mgr) {
        return false;
    }
    return mgr->OnLButtonDown(keyFlags, x, y);
}

RVA(0x000949a0, 0x26)
b32 CGruntzWnd::OnLButtonUp(u16 keyFlags, i32 x, i32 y) {
    CGruntzMgr* mgr = GameMgr();
    if (!mgr) {
        return false;
    }
    return mgr->OnLButtonUp(keyFlags, x, y);
}

RVA(0x000949e0, 0x26)
b32 CGruntzWnd::OnMouseMove(u16 keyFlags, i32 x, i32 y) {
    CGruntzMgr* mgr = GameMgr();
    if (!mgr) {
        return false;
    }
    return mgr->OnMouseMove(keyFlags, x, y);
}

RVA(0x00094a20, 0x26)
b32 CGruntzWnd::OnRButtonDown(u16 keyFlags, i32 x, i32 y) {
    CGruntzMgr* mgr = GameMgr();
    if (!mgr) {
        return false;
    }
    return mgr->OnRButtonDown(keyFlags, x, y);
}

RVA(0x00094a60, 0x26)
b32 CGruntzWnd::OnRButtonUp(u16 keyFlags, i32 x, i32 y) {
    CGruntzMgr* mgr = GameMgr();
    if (!mgr) {
        return false;
    }
    return mgr->OnRButtonUp(keyFlags, x, y);
}

RVA(0x00094aa0, 0x26)
b32 CGruntzWnd::OnLButtonDblClick(u16 keyFlags, i32 x, i32 y) {
    CGruntzMgr* mgr = GameMgr();
    if (!mgr) {
        return false;
    }
    return mgr->OnLButtonDblClick(keyFlags, x, y);
}

RVA(0x00094ae0, 0x26)
b32 CGruntzWnd::OnRButtonDblClick(u16 keyFlags, i32 x, i32 y) {
    CGruntzMgr* mgr = GameMgr();
    if (!mgr) {
        return false;
    }
    return mgr->OnRButtonDblClick(keyFlags, x, y);
}

RVA(0x00094b20, 0x49)
b32 CGruntzWnd::OnActivateApp(WPARAM wParam, LPARAM lParam) {
    CGruntzMgr* mgr = GameMgr();
    if (mgr) {
        mgr->HandleAppActivation(wParam, lParam);
    }
    if (!wParam) {
        while (ShowCursor(true) < 0) {
        }
    }
    return CGameWnd::OnActivateApp(wParam, lParam);
}

RVA(0x00094b90, 0x1b)
b32 CGruntzWnd::OnClose() {
    CGruntzMgr* mgr = GameMgr();
    if (mgr) {
        mgr->StopAudio();
    }
    return CGameWnd::OnClose();
}

RVA(0x00094bc0, 0x31)
b32 CGruntzWnd::OnPaint() {
    CGruntzMgr* mgr = GameMgr();
    if (mgr && mgr->OnPaint()) {
        if (m_hwnd) {
            ValidateRect(m_hwnd, NULL);
        }
        return true;
    }
    return false;
}

RVA_COMPGEN(0x00094c10, 0x16, ??1CGameWnd@@UAE@XZ)
RVA_COMPGEN(0x00094d80, 0x2f, ??_GCGameWnd@@UAEPAXI@Z)
