#ifndef GRUNTZ_NET_MULTIMGR_H
#define GRUNTZ_NET_MULTIMGR_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/MultiPlayer.h>
#include <Gruntz/PlayerSlot.h>
#include <Ints.h>

#include <dplay.h>

class CGruntzCommand;
class CGruntzMgr;
class CMulti;
class CNetMgr;
class CPlayer;
struct CNetPacketPrefix;

GZ_ENUM_CONST_BEGIN(NetCommandRecordLayout)
    NET_COMMAND_RING = 128,
    NET_COMMAND_RECORD_PAYLOAD_BYTES = 0x400
GZ_ENUM_CONST_END(NetCommandRecordLayout)

struct GruntRec {
    i32 m_sequence;
    i32 m_checksum;
    u8 m_entryCount;
    i32 m_payloadLength;
    u8 m_payload[NET_COMMAND_RECORD_PAYLOAD_BYTES];
};

GruntRec* AllocateGruntRecord(i32 clear);
void RecycleGruntRecord(GruntRec* record);

class CMultiMgr {
public:
    CMultiMgr() {
        Clear();
    }
    ~CMultiMgr();

    b32 Init(CGruntzMgr* mgr, CMulti* owner, CNetMgr* netMgr);
    void Term();
    void Reset();
    void Clear();

    i32 ReceiveMessages(unsigned long elapsedMs);
    b32 Dispatch(i32 senderId, CNetPacketPrefix* message, i32 messageSize);
    b32 DispatchSystemMessage(LPDPMSG_GENERIC message, i32 messageSize);

    i32 SendMessages();
    i32 SendDropMessages();
    b32 SendDropMessage(i32 sequence, GruntRec* record, u8 flags, i32 sourceSlot, i32 recipientId);
    i32 SendNormalMessages();
    b32 SendNormalMessage(CMultiPlayer* slot, i32 sequence);

    CMultiPlayer* AddPlayer(i32 index, i32 state);
    CMultiPlayer* FindSlotByPlayerId(i32 playerId);
    void CheckDroppedPlayers();
    CMultiPlayer* GetDeadPlayer(unsigned long latencyThreshold);
    b32 IsEveryoneAlive(unsigned long latencyLimit);
    void KeepEveryoneAlive();

    b32 AdvanceFrame();
    b32 ReadyForSequence(i32 sequence);
    b32 AllPeerWindowsReached(i32 sequence);
    void RecordSequenceForAllSlots(i32 sequence);
    void RecordPeerWindowForAllSlots(i32 sequence);
    void ScheduleCommand(CGruntzCommand* command, u8 tickOffset);
    CGruntzCommand* GetCommandAtTick(i32 commandTick);

    b32 VerifyChecksums();
    i32 ComputeChecksum();
    void BuildGruntzCrcInfo();

    void SetLocalPlayer(CPlayer* player) {
        m_localPlayer = player;
    }
    i32 GetCommandTick() const {
        return m_commandTick;
    }

    CGruntzMgr* m_mgr;
    CMulti* m_owner;
    CNetMgr* m_netMgr;
    CPlayer* m_localPlayer;
    i32 m_commandTick;
    b32 m_batchBuilt;
    i32 m_sequence;
    i32 m_commandPeriod;
    CMultiPlayer m_slots[PLAYER_SLOT_COUNT];
    CGruntzCommand* m_commandByTick[NET_COMMAND_RING];
    GruntRec m_commandRecords[NET_COMMAND_RING];
};

#endif // GRUNTZ_NET_MULTIMGR_H
