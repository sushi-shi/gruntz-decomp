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
    void Destroy();

    virtual b32 PreDispatchMessage(UINT msg, WPARAM wParam, LPARAM lParam) OVERRIDE;
    virtual b32 HandleWindowCommand(i32 notifyCode, i32 cmdId, i32 lParam) OVERRIDE;
    virtual b32 OnClose() OVERRIDE;
    virtual b32 OnPaint() OVERRIDE;
    virtual b32 OnChar(WPARAM charCode, LPARAM keyData) OVERRIDE;
    virtual b32 OnKeyDown(WPARAM virtualKey, LPARAM keyData) OVERRIDE;
    virtual b32 OnKeyUp(WPARAM virtualKey, LPARAM keyData) OVERRIDE;
    virtual b32 OnActivateApp(WPARAM wParam, LPARAM lParam) OVERRIDE;
    virtual b32 OnLButtonDown(WPARAM keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnRButtonDown(WPARAM keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnLButtonUp(WPARAM keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnRButtonUp(WPARAM keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnMouseMove(WPARAM keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnLButtonDblClk(WPARAM keyFlags, i32 x, i32 y) OVERRIDE;
    virtual b32 OnRButtonDblClk(WPARAM keyFlags, i32 x, i32 y) OVERRIDE;

    CGruntzMgr* GameMgr() {
        return static_cast<CGruntzMgr*>(m_owner->GetGameManager());
    }
};

#endif // GRUNTZ_GRUNTZWND_H
