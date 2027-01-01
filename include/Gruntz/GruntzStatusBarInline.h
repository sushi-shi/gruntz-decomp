#ifndef GRUNTZ_GRUNTZ_GRUNTZSTATUSBARINLINE_H
#define GRUNTZ_GRUNTZ_GRUNTZSTATUSBARINLINE_H

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/GruntzWnd.h>
#include <Gruntz/Play.h>
#include <Gruntz/SBI_ImageSet.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundMgrInline.h>
#include <Gruntz/SoundState.h>

static __inline void HiCueFind() {
    CSoundMgr* registry = g_gameReg->World()->SoundRegistry();
    if (registry->IsSilent() == false) {
        CObject* obj = registry->Lookup("GAME_TABHIGHLIGHT1");
        if (obj) {
            static_cast<CSound*>(obj)->PlayIfElapsed(g_soundVolumePercent, 0, 0, false);
        }
    }
}

static __inline void HiCueLookup() {
    g_gameReg->World()->SoundRegistry()->PlayCue("GAME_TABHIGHLIGHT1");
}

static __inline void HiCueTimed() {
    PlayRegistryCueIfElapsed(g_gameReg->World()->SoundRegistry(), "GAME_TABHIGHLIGHT1");
}

static __inline void
PlayVisibleTabCue(CGruntzStatusBar* statusBar, StatusBarTab tab, const char* cueKey) {
    if (statusBar->GetActiveTab() == tab && statusBar->GetDockState() != STATUSBAR_HIDDEN) {
        PlayRegistryCueIfElapsed(g_gameReg->World()->SoundRegistry(), cueKey);
    }
}

static __inline void PostGameWindowCommand(i32 commandId) {
    PostMessageA(g_gameReg->GetGameWindow()->GetHwnd(), WM_COMMAND, commandId, 0);
}

inline b32 CGruntzStatusBar::BeginGruntPlacement(i32 slot) {
    if (!(static_cast<CPlay*>(g_gameReg->GetCurrentState()))->SelectCursor(0x66)) {
        return false;
    }
    HiCueTimed();
    m_selectedGruntOvenSlot = slot;
    m_gruntOvenSlots[slot].m_frameIndex = 1;
    if (m_gruntOvenImages[slot]) {
        m_gruntOvenImages[slot]->SetFrameIndex(1);
    }
    return true;
}

#endif // GRUNTZ_GRUNTZ_GRUNTZSTATUSBARINLINE_H
