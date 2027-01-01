#ifndef GRUNTZ_GRUNTZ_PLAYINLINE_H
#define GRUNTZ_GRUNTZ_PLAYINLINE_H

#include <DinMgr2/DirectInputMgr.h>
#include <Gruntz/ControlMgr.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/LevelTimer.h>
#include <Gruntz/MiniMap.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayerSlot.h>
#include <MidiMgr/MidiMgr.h>
#include <Wap/Wap.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/PageMgr.h>
#include <Wwd/TransientDrawList.h>
#include <Wwd/WorldMgr.h>

#include <string.h>

#define SELECTION_GROUP_KEY(slot)                                                                  \
    if (g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON5)) {                                  \
        g_pGruntzMgr->GetGruntMgr()->GroupSelectedGruntz(slot);                                    \
    } else {                                                                                       \
        g_pGruntzMgr->GetGruntMgr()->SelectGroup(slot);                                            \
    }

inline void CPlay::CancelDefeatCountdown() {
    SetDefeatCountdown(false, 0xbb7);
    m_statusBar->LockDestructButton(true);
}

inline void CPlay::DrawMiniMap() {
    if (m_minimap != NULL && m_statusBar->GetPos() != STATUSBAR_HIDDEN
        && m_statusBar->GetActiveTab() != TAB_GAME) {
        RECT rect;
        if (m_statusBar->GetPos() == STATUSBAR_DOCK_LEFT) {
            SetRect(&rect, 20, 5, 140, 125);
        } else {
            SetRect(
                &rect,
                g_pGruntzMgr->GetModeSize().cx - 140,
                5,
                g_pGruntzMgr->GetModeSize().cx - 20,
                125
            );
        }
        m_minimap->Update(g_frameDelta, false);
        m_minimap->Draw(m_world->GetPageMgr()->GetBackPage(), &rect);
    }
}

inline void CPlay::UpdateAmbientMusic() {
    if (m_introMusicComplete == false) {
        if (m_introMusicTimer.Expired()) {
            char sequenceName[64];
            wsprintfA(sequenceName, "AMBIENT%d", GetMidi());
            if (g_pGruntzMgr->IsMusicEnabled() != false) {
                m_mgr->GetMidiMgr()->PlaySequence(sequenceName, true);
            } else {
                m_mgr->GetMidiMgr()->SelectSequence(sequenceName);
                m_mgr->GetMidiMgr()->SetCurrentLooping(true);
            }
            m_introMusicComplete = true;
        }
    }
}

#endif // GRUNTZ_GRUNTZ_PLAYINLINE_H
