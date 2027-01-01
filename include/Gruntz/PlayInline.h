#ifndef GRUNTZ_GRUNTZ_PLAYINLINE_H
#define GRUNTZ_GRUNTZ_PLAYINLINE_H

#include <DDrawMgr/DynamicMgr.h>
#include <DinMgr2/DirectInputMgr.h>
#include <Gruntz/ControlMgr.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LevelTimer.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/WorldMgr.h>
#include <MidiMgr/MidiMgr.h>
#include <Wap/Wap.h>
#include <Wwd/PageMgr.h>
#include <Wwd/TransientDrawList.h>

#include <string.h>

#define SELECTION_GROUP_KEY(slot)                                                                  \
    if (g_gameplayInput->GetHeldButtons() & IDX(INPUT_BUTTON5)) {                                  \
        g_gameReg->GetGruntMgr()->GroupSelectedGruntz(slot);                                       \
    } else {                                                                                       \
        g_gameReg->GetGruntMgr()->SelectGroup(slot);                                               \
    }

inline void CPlay::UpdateAmbientMusic() {
    if (m_introMusicComplete == false) {
        if (m_introMusicTimer.Expired()) {
            char sequenceName[64];
            wsprintfA(sequenceName, "AMBIENT%d", GetMidi());
            if (g_gameReg->m_musicEnabled != false) {
                m_mgr->m_midi->PlaySequence(sequenceName, true);
            } else {
                m_mgr->m_midi->SelectSequence(sequenceName);
                m_mgr->m_midi->SetCurrentLooping(true);
            }
            m_introMusicComplete = true;
        }
    }
}

#endif // GRUNTZ_GRUNTZ_PLAYINLINE_H
