#ifndef GRUNTZ_GRUNTZ_GRUNTZSTATUSBARINLINE_H
#define GRUNTZ_GRUNTZ_GRUNTZSTATUSBARINLINE_H

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/GruntzWnd.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/SBI_ImageSet.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundMgrInline.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/Sprite.h>

static __inline void SetSpriteScreenX(CSprite* sprite, i32 x) {
    sprite->m_screenX = x;
}

static __inline void SetSpriteScreenY(CSprite* sprite, i32 y) {
    sprite->m_screenY = y;
}

static __inline void HiCueFind() {
    CSoundMgr* registry = g_gameReg->World()->SoundRegistry();
    if (registry->IsSilent() == false) {
        CSound* cue = registry->GetSound("GAME_TABHIGHLIGHT1");
        if (cue != NULL) {
            cue->Play(g_soundVolumePercent, 0, 0, false);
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

static __inline void PostGameWindowCommand(GruntzCommandId commandId) {
    PostMessageA(g_gameReg->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(commandId), 0);
}

static __inline i32 GetResourceCategory(i32 pickup) {
    if (pickup >= PICKUP_BRICKZ_FIRST) {
        return RESOURCE_BRICKZ;
    }
    if (pickup >= PICKUP_TOYZ_FIRST) {
        return RESOURCE_TOYZ;
    }
    return RESOURCE_TOOLZ;
}

inline b32 CGruntzStatusBar::BeginGruntPlacement(i32 slot) {
    if (!(static_cast<CPlay*>(g_gameReg->GetCurrentState()))->SelectCursor(0x66)) {
        return false;
    }
    HiCueTimed();
    m_selectedGruntOvenSlot = slot;
    m_gruntOvenSlots[slot].m_frameIndex = GRUNT_OVEN_FRAME_EMPTY;
    if (m_gruntOvenImages[slot]) {
        m_gruntOvenImages[slot]->SetFrameIndex(GRUNT_OVEN_FRAME_EMPTY);
    }
    return true;
}

#endif // GRUNTZ_GRUNTZ_GRUNTZSTATUSBARINLINE_H
