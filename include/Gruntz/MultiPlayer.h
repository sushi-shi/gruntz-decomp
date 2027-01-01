#ifndef GRUNTZ_NET_MULTIPLAYER_H
#define GRUNTZ_NET_MULTIPLAYER_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/PlayerSlot.h>
#include <Ints.h>

class CMulti;
class CPlayerSlot;
struct GruntRec;

GZ_ENUM_BEGIN(NetSlotState)
    NETSLOT_EMPTY = 0,
    NETSLOT_INACTIVE = 1,
    NETSLOT_DONE = NETSLOT_INACTIVE,
    NETSLOT_LOCAL = 2,
    NETSLOT_REMOTE = 3,
    NETSLOT_ACTIVE = NETSLOT_REMOTE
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
    void ClearCommandWindow() {
        ClearRecords();
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            m_drainAckFlags[i] = 0;
        }
        ClearAdvance(ReceivedAhead());
        ClearAdvance(PeerReceivedAhead());
    }

    b32 ProcessPacket(i32 playerId, u8* packet, i32 packetSize);
    inline void QueueRecord(GruntRec* record, u8 entryCount, u8* cursor, i32 remaining);
    void RecordReceivedSequence(i32 sequence);
    void RecordPeerWindowBase(i32 sequence);

    b32 IsAdvance(i32* sequences, i32 sequence);
    void AddAdvance(i32* sequences, i32 sequence);
    void RemoveAdvance(i32* sequences, i32 sequence);
    void ClearAdvance(i32* sequences);
    char* AdvanceToString(i32* sequences);

    void AddRecord(GruntRec* record);
    void RemoveRecord(i32 sequence);
    void GetRecordRange(i32* minimum, i32* maximum);
    GruntRec* FindRecord(i32 sequence);
    void ClearRecords();

    b32 DrainAcknowledged();
    void Drop();

    CString GetName();
    CPlayerSlot* const& GetPlayer() const {
        return m_player;
    }
    b32 IsDraining() const {
        return m_isDraining;
    }
    i32* ReceivedAhead() {
        return m_receivedAhead;
    }
    i32* PeerReceivedAhead() {
        return m_peerReceivedAhead;
    }
    i32 GetContiguousSequence() const {
        return m_contiguousSequence;
    }
    b32 HasReceivedThrough(i32 sequence) const {
        return !(m_contiguousSequence < sequence);
    }

    NetSlotState m_state;
    b32 m_isDraining;
    i32 m_drainSequence;
    CPlayerSlot* m_player;
    i32 m_latency;
    i32 m_contiguousSequence;
    i32 m_peerWindowBase;
    CMulti* m_owner;
    CPtrList m_records;
    b32 m_drainAckFlags[PLAYER_SLOT_COUNT];
    i32 m_receivedAhead[NET_ADVANCE_COUNT];
    i32 m_peerReceivedAhead[NET_ADVANCE_COUNT];
};

#endif // GRUNTZ_NET_MULTIPLAYER_H
