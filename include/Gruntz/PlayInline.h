#ifndef GRUNTZ_GRUNTZ_PLAYINLINE_H
#define GRUNTZ_GRUNTZ_PLAYINLINE_H

#include <DinMgr2/DirectInputMgr.h>
#include <Gruntz/ControlMgr.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LevelTimer.h>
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

inline void CPlay::UpdateAmbientMusic() {
    if (m_introMusicComplete == false) {
        if (m_introMusicTimer.Expired()) {
            char sequenceName[64];
            wsprintfA(sequenceName, "AMBIENT%d", GetMidi());
            if (g_pGruntzMgr->m_musicEnabled != false) {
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
