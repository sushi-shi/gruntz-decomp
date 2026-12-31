#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Play.h>
#include <Gruntz/StatusBarMgr.h>
#include <Ints.h>

RVA(0x0010bc30, 0x78)
void CStatusBarMgr::StartDestructWarning(i32 countdownMs) {
    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    m_destructWarningState = DESTRUCT_WARNING_FORWARD;
    m_destructButtonFrame = DESTRUCT_FRAME_WARNING_FIRST;
    m_destructWarningClock.Start(
        g_buteMgr.GetDword("StatusBar", "DestructButtonWarningDelay", 50)
    );
    play->SetDefeatCountdown(true, countdownMs);
    LockDestructButton(false);
}
