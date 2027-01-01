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
#include <Gruntz/SoundState.h>
#include <Gruntz/Sprite.h>

static __inline void SetSpriteScreenX(CSprite* sprite, i32 x) {
    sprite->m_screenX = x;
}

static __inline void SetSpriteScreenY(CSprite* sprite, i32 y) {
    sprite->m_screenY = y;
}

#define PLAY_TAB_SOUND(tab, key)                                                                   \
    if (m_activeTab == tab && m_position != STATUSBAR_HIDDEN) {                                    \
        g_gameReg->World()->SoundRegistry()->PlaySound(key);                                       \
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
    g_gameReg->World()->SoundRegistry()->PlaySound("GAME_TABHIGHLIGHT1");
    m_selectedGruntOvenSlot = slot;
    m_gruntOvenSlots[slot].m_frameIndex = GRUNT_OVEN_FRAME_EMPTY;
    if (m_gruntOvenImages[slot]) {
        m_gruntOvenImages[slot]->SetFrameIndex(GRUNT_OVEN_FRAME_EMPTY);
    }
    return true;
}

#endif // GRUNTZ_GRUNTZ_GRUNTZSTATUSBARINLINE_H
