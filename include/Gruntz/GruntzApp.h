#ifndef GRUNTZ_GRUNTZ_GRUNTZAPP_H
#define GRUNTZ_GRUNTZ_GRUNTZAPP_H

#include <rva.h>

#include <Gruntz/GruntzCommandId.h>
#include <Wap32/Wap32.h>

class CGruntzApp : public CGameApp {
public:
    CGruntzApp();
    virtual ~CGruntzApp() OVERRIDE;

    virtual void Term() OVERRIDE;
    virtual CGameWnd* OnCreateGameWindow() OVERRIDE;

    virtual b32 Init(
        HANDLE hInstance,
        const char* szWindowName,
        const char* szGameIdentifier,
        char* szCmdLine,
        i32 windowClassFlags,
        i32 windowWidth,
        i32 windowHeight
    ) OVERRIDE;
    virtual void ShowError() OVERRIDE;

    RVA(0x00080aa0, 0x5)
    virtual b32 OnCommand(u16 notifyCode, u32 cmdId, long lParam) OVERRIDE {
        return false;
    }

    void DisplayMessage(const char* msg, HWND hParent);
    virtual CGameMgr* OnCreateGameManager() OVERRIDE;
    static BOOL CALLBACK ErrorDialogProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
};

#endif // GRUNTZ_GRUNTZ_GRUNTZAPP_H
