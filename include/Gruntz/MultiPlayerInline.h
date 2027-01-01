#ifndef GRUNTZ_NET_MULTIPLAYERINLINE_H
#define GRUNTZ_NET_MULTIPLAYERINLINE_H

#include <NetMgr/NetMgr.h>

inline void ResetNetCmdSlotCommandWindow(CMultiPlayer* slot) {
    slot->ClearRecords();
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        slot->m_drainAckFlags[i] = 0;
    }
    slot->ClearSequenceSet(slot->ReceivedAhead());
    slot->ClearSequenceSet(slot->PeerReceivedAhead());
}

#endif // GRUNTZ_NET_MULTIPLAYERINLINE_H
