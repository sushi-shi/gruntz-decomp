#ifndef GRUNTZ_GRUNTZWND_H
#define GRUNTZ_GRUNTZWND_H

#include <rva.h>

#include <Gruntz/GruntzMgr.h>
#include <Ints.h>
#include <Wap32/Wap32.h>

class CGruntzWnd : public CGameWnd {
public:
    CGruntzWnd();
    virtual ~CGruntzWnd() OVERRIDE;

    b32 CreateAndShow(CREATESTRUCTA* params, CGameApp* owner);
    void Term();

    virtual b32 OnMessage(UINT msg, WPARAM wParam, LPARAM lParam) OVERRIDE;
    virtual b32 OnCommand(u16 notifyCode, u32 cmdId, long lParam) OVERRIDE;
    virtual b32 OnClose() OVERRIDE;
    virtual b32 OnPaint() OVERRIDE;
    virtual b32 OnChar(WPARAM charCode, LPARAM keyData) OVERRIDE;
    virtual b32 OnKeyDown(WPARAM virtualKey, LPARAM keyData) OVERRIDE;
    virtual b32 OnKeyUp(WPARAM virtualKey, LPARAM keyData) OVERRIDE;
    virtual b32 OnActivateApp(WPARAM wParam, LPARAM lParam) OVERRIDE;
    virtual b32 OnLButtonDown(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnRButtonDown(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnLButtonUp(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnRButtonUp(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnMouseMove(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnLButtonDblClick(u16 keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnRButtonDblClick(u16 keyFlags, i32 x, i32 y) OVERRIDE;

    CGruntzMgr* GameMgr() {
        return static_cast<CGruntzMgr*>(m_owner->GetGameManager());
    }
};

#endif // GRUNTZ_GRUNTZWND_H
