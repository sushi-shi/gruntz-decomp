#ifndef GRUNTZ_NET_MULTIPLAYER_H
#define GRUNTZ_NET_MULTIPLAYER_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/PlayerSlot.h>
#include <Ints.h>

class CMulti;
class CPlayerSlot;
struct NetFrame;

GZ_ENUM_BEGIN(NetSlotState)
    NETSLOT_EMPTY = 0,
    NETSLOT_INACTIVE = 1,
    NETSLOT_LOCAL = 2,
    NETSLOT_REMOTE = 3
GZ_ENUM_END(NetSlotState)

GZ_ENUM_CONST_BEGIN(NetAdvance)
    NET_ADVANCE_NONE = -1,
    NET_ADVANCE_COUNT = 3
GZ_ENUM_CONST_END(NetAdvance)

class CMultiPlayer {
public:
    CMultiPlayer();
    ~CMultiPlayer();

    b32 Init(CMulti* owner, CPlayerSlot* player, i32 state);
    void Term();
    void Reset();
    void Clear();
    void ClearNetFrameState() {
        ClearNetFrames();
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            m_dropAcks[i] = false;
        }
        ClearAdvance(ReadyAdvance());
        ClearAdvance(AckAdvance());
    }

    b32 ProcessMsg(unsigned long playerId, u8* packet, unsigned long packetSize);
    void SetNetFrameReady(i32 netFrame);
    void SetNetFrameAck(i32 netFrame);

    b32 IsAdvance(i32* advance, i32 netFrame);
    void AddAdvance(i32* advance, i32 netFrame);
    void RemoveAdvance(i32* advance, i32 netFrame);
    void ClearAdvance(i32* advance);
    char* AdvanceToString(i32* advance);

    void AddNetFrame(NetFrame* frame);
    void RemoveNetFrame(i32 netFrame);
    void GetNetFrameExtents(i32* minimum, i32* maximum);
    NetFrame* FindNetFrame(i32 netFrame);
    void ClearNetFrames();

    b32 IsDropAcknowledged();
    void Drop();

    CString GetName();
    CPlayerSlot* GetPlayer() const {
        return m_player;
    }
    void Disconnect() {
        Reset();
        CPlayerSlot* player = GetPlayer();
        m_state = NETSLOT_INACTIVE;
        player->SetDropped(true);
    }
    b32 IsActiveRemote() const {
        return m_state == NETSLOT_REMOTE && m_dropping == false;
    }
    b32 IsDropping() const {
        return m_dropping;
    }
    NetSlotState GetState() const {
        return m_state;
    }
    void SetState(NetSlotState state) {
        m_state = state;
    }
    i32 GetMsSinceMessage() const {
        return m_msSinceMessage;
    }
    void SetMsSinceMessage(i32 msSinceMessage) {
        m_msSinceMessage = msSinceMessage;
    }
    i32 GetDropNetFrame() const {
        return m_dropNetFrame;
    }
    i32 GetAckNetFrame() const {
        return m_ackNetFrame;
    }

    i32* ReadyAdvance() {
        return m_readyAdvance;
    }
    i32* AckAdvance() {
        return m_ackAdvance;
    }
    i32 GetReadyNetFrame() const {
        return m_readyNetFrame;
    }
    b32 IsNetFrameReady(i32 netFrame) const {
        return !(m_readyNetFrame < netFrame);
    }

    NetSlotState m_state;
    b32 m_dropping;
    i32 m_dropNetFrame;
    CPlayerSlot* m_player;
    i32 m_msSinceMessage;
    i32 m_readyNetFrame;
    i32 m_ackNetFrame;
    CMulti* m_owner;
    CPtrList m_netFrames;
    b32 m_dropAcks[PLAYER_SLOT_COUNT];
    i32 m_readyAdvance[NET_ADVANCE_COUNT];
    i32 m_ackAdvance[NET_ADVANCE_COUNT];
};

#endif // GRUNTZ_NET_MULTIPLAYER_H
