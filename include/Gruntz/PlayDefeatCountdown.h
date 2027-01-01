#ifndef GRUNTZ_GRUNTZ_PLAYDEFEATCOUNTDOWN_H
#define GRUNTZ_GRUNTZ_PLAYDEFEATCOUNTDOWN_H

#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/Play.h>

inline void CPlay::CancelDefeatCountdown() {
    SetDefeatCountdown(false, 0xbb7);
    m_statusBar->LockDestructButton(true);
}

#endif // GRUNTZ_GRUNTZ_PLAYDEFEATCOUNTDOWN_H
