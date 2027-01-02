#ifndef GRUNTZ_GRUNTZ_GRUNTZSTATUSBARINLINE_H
#define GRUNTZ_GRUNTZ_GRUNTZSTATUSBARINLINE_H

#include <Dsndmgr/DirectSoundBuffer.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/GruntzWnd.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/SBI_ImageSet.h>
#include <Gruntz/ToolCursorId.h>
#include <Wap/ImageSet.h>
#include <Wap/Sound.h>
#include <Wap/SoundMgr.h>
#include <Wap/SoundState.h>
#include <Wap/Wap.h>

#define PLAY_TAB_SOUND(tab, key)                                                                   \
    if (m_activeTab == tab && m_position != STATUSBAR_HIDDEN) {                                    \
        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound(key);                                      \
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
    if (!(static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))
             ->SelectCursor(IDX(CURSOR_FLAILINGGRUNT))) {
        return false;
    }
    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
    m_selectedGruntOvenSlot = slot;
    m_gruntOvenSlots[slot].m_frameIndex = GRUNT_OVEN_FRAME_EMPTY;
    if (m_gruntOvenImages[slot]) {
        m_gruntOvenImages[slot]->SetFrameIndex(GRUNT_OVEN_FRAME_EMPTY);
    }
    return true;
}

#endif // GRUNTZ_GRUNTZ_GRUNTZSTATUSBARINLINE_H
