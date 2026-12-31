#ifndef GRUNTZ_GRUNTZ_BATTLEZROUTEINLINE_H
#define GRUNTZ_GRUNTZ_BATTLEZROUTEINLINE_H

#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/PlayerSlot.h>

#include <stdlib.h>

inline i32 CBattlezAiController::ChooseOpponent() const {
    i32 player = rand() % PLAYER_SLOT_COUNT;
    if (player == m_playerIndex) {
        ++player;
    }
    return player % PLAYER_SLOT_COUNT;
}

#endif // GRUNTZ_GRUNTZ_BATTLEZROUTEINLINE_H
