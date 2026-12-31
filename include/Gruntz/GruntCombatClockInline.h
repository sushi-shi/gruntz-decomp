#ifndef GRUNTZ_GRUNTCOMBATCLOCKINLINE_H
#define GRUNTZ_GRUNTCOMBATCLOCKINLINE_H

#include <ButeMgr/ButeMgr.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/Grunt.h>

inline void CGrunt::StartHudRetireTimer() {
    m_hudRetireTiming.Start(g_buteMgr.GetDword("Grunt", "CombatTimeout", 0x1388));
}

inline void CGrunt::ArmCombatTimeout() {
    m_combatTiming.Start(g_buteMgr.GetDword("Grunt", "CombatTimeout", 0x1388));
}

#endif // GRUNTZ_GRUNTCOMBATCLOCKINLINE_H
