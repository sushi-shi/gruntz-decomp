#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/CommandMgr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntzCommand.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Multi.h>
#include <Gruntz/MultiPlayer.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/ScanGridMacros.h>
#include <Ints.h>
#include <NetMgr/NetMgr.h>
#include <NetMgr/NetSlotState.h>
#include <Pix16.h>
#include <RezMgr/rezmgr.h>
#include <Utils/PtrListPool.h>

#include <dplay.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

DATA(0x00249858)
char g_gameRecvBuf[NET_RECEIVE_BUFFER_BYTES];
DATA(0x0024a058)
NetNormalMsg g_sendNormalMsg;
DATA(0x0024a8a8)
NetDropMsg g_sendDropMsg;

RVA_DYNINIT(0x000beef0, 0xa, s_freeList)
RVA_DYNINIT(0x000bef10, 0xd, s_freeList)
RVA_DYNINIT(0x000bef30, 0xe, s_freeList)
RVA_DYNINIT(0x000bef50, 0x1f, s_freeList)
template<> DATA(0x0024aca8)
CPtrList CPtrListPool<GruntRec>::s_freeList(0xa);

static void NoopSync(CGruntzCommand* command);

RVA(0x000bef80, 0x51)
b32 CMultiMgr::Init(CGruntzMgr* mgr, CMulti* owner, CNetMgr* netMgr) {
    if (mgr == NULL) {
        return false;
    }
    if (owner == NULL) {
        return false;
    }
    if (netMgr == NULL) {
        return false;
    }
    m_mgr = mgr;
    m_owner = owner;
    m_netMgr = netMgr;
    Reset();
    m_commandPeriod = owner->m_cmdDelay;
    return true;
}

RVA(0x000bf000, 0xd5)
void CMultiMgr::Term() {
    m_mgr = NULL;
    m_owner = NULL;
    m_netMgr = NULL;
    m_localPlayer = NULL;
    m_commandTick = 0;
    m_batchBuilt = false;
    m_sequence = 0;
    m_commandPeriod = 1;
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_slots[i];
        slot->m_isDraining = false;
        slot->m_drainSequence = 0;
        slot->m_state = NETSLOT_EMPTY;
        slot->m_player = NULL;
        slot->m_latency = 0;
        slot->m_contiguousSequence = 0;
        slot->m_peerWindowBase = 0;
        slot->m_owner = NULL;
        slot->ClearRecords();
        slot->Clear();
        slot->ClearAdvance(slot->ReceivedAhead());
        slot->ClearAdvance(slot->PeerReceivedAhead());
    }
    for (i32 j = 0; j < 128; j++) {
        m_commandByTick[j] = NULL;
    }
    for (i32 k = 0; k < 128; k++) {
        m_commandRecords[k].m_sequence = 0;
        m_commandRecords[k].m_entryCount = 0;
        m_commandRecords[k].m_payloadLength = 0;
        m_commandRecords[k].m_checksum = 0;
    }
    CPtrList& freeList = CPtrListPool<GruntRec>::s_freeList;
    while (!freeList.IsEmpty()) {
        GruntRec* p = static_cast<GruntRec*>(freeList.RemoveTail());
        if (p) {
            delete p;
        }
    }
}

RVA(0x000bf120, 0x11)
void CMultiPlayer::Clear() {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        m_drainAckFlags[i] = 0;
    }
}

RVA(0x000bf150, 0x58)
void CMultiMgr::Reset() {
    m_commandTick = 0;
    m_batchBuilt = false;
    m_sequence = 0;
    i32 i;
    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        m_slots[i].Reset();
    }

    for (i = 0; i < 128; i++) {
        m_commandByTick[i] = NULL;
    }
    for (i = 0; i < 128; i++) {
        m_commandRecords[i].m_sequence = 0;
        m_commandRecords[i].m_entryCount = 0;
        m_commandRecords[i].m_payloadLength = 0;
        m_commandRecords[i].m_checksum = 0;
    }
}

// @early-stop
RVA(0x000bf1d0, 0x2a4)
void CMultiMgr::BuildGruntzCrcInfo() {
    char szLine[0x100] = "";

    CString info("crc info for all gruntz:\n------------------------\n");

    for (i32 player = 0; player < PLAYER_SLOT_COUNT; player++) {
        for (i32 g = 0; g < TM_UNITS_PER_PLAYER; g++) {

            CGrunt* grunt = m_owner->Mgr()->m_triggerMgr->UnitAt(player, g);
            if (grunt == NULL) {
                continue;
            }
            i32 rnd = rand();
            PickupType type = grunt->GetActivePickupType();
            i32 wp;
            PRIO(wp, type);
            b32 da = grunt->m_daFlag;
            PickupType toy = grunt->GetCarriedToyType();
            PickupType tool = grunt->ResolveEquippedToolType(type);
            wsprintfA(
                szLine,
                "[p=%d][g=%d][health=%d][x=%d][y=%d][dir=%d][stm=%d][ttl=%d][tool=%d]"
                "[toy=%d][da=%d][wp=%d][iic=%d][qat=%d][qax=%d][ia=%d][iad=%d][rnd=%d]\n",
                player,
                g,
                grunt->GetHealth(),
                grunt->GetSpriteObject()->m_screenX,
                grunt->GetSpriteObject()->m_screenY,
                grunt->m_facing.m_direction,
                grunt->GetStamina(),
                grunt->GetToyTimePercent(),
                tool,
                toy,
                da,
                wp,
                grunt->m_inCombat,
                grunt->IsAttackQueued(),
                grunt->GetArrivalAction(),
                grunt->IsAttackWindupActive(),
                grunt->m_neighborScanEnabled,
                rnd
            );
            info += "\n";
            info += szLine;
        }
    }
    m_owner->DisplayError(static_cast<const char*>(info), 0);
}

RVA(0x000bf530, 0x3b)
GruntRec* AllocateGruntRecord(i32 clearRecord) {
    CPtrList& freeList = CPtrListPool<GruntRec>::s_freeList;
    if (freeList.GetCount()) {
        GruntRec* record = static_cast<GruntRec*>(freeList.RemoveTail());
        if (clearRecord) {
            memset(record, 0, sizeof(GruntRec));
        }
        return record;
    }
    return new GruntRec;
}

RVA(0x000bf580, 0x10)
void RecycleGruntRecord(GruntRec* record) {
    CPtrListPool<GruntRec>::s_freeList.AddTail(record);
}

RVA(0x000bf5a0, 0x110)
i32 CMultiMgr::ReceiveMessages(unsigned long elapsedMs) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        if (m_slots[i].m_state == NETSLOT_ACTIVE) {
            m_slots[i].m_latency += elapsedMs;
        }
    }

    i32 status = DP_OK;
    i32 availableCount = m_netMgr->GetMessageCount(m_localPlayer);

    DPID senderId = 0;
    DWORD messageSize = sizeof(g_gameRecvBuf);
    i32 received = 0;
    while (status == DP_OK && availableCount > 0 && m_owner->m_pollAbort == false) {
        messageSize = sizeof(g_gameRecvBuf);
        status = m_netMgr->ReceiveMessage(&senderId, m_localPlayer, g_gameRecvBuf, &messageSize);
        if (status == DP_OK) {
            availableCount--;
            received++;
            if (senderId != m_localPlayer->GetPlayerId()) {

                CNetWireMsg wire;
                wire.m_bytes = g_gameRecvBuf;
                Dispatch(senderId, wire.m_prefix, messageSize);
            }
        }
    }
    return received;
}

RVA(0x000bf700, 0x82)
b32 CMultiMgr::Dispatch(i32 senderId, CNetPacketPrefix* message, i32 messageSize) {
    if (!message) {
        return false;
    }
    if (senderId == 0) {
        CNetWireMsg wire;
        wire.m_prefix = message;
        return DispatchSystemMessage(wire.m_system, messageSize);
    }
    CMultiPlayer* slot = FindSlotByPlayerId(senderId);
    if (!slot) {
        return false;
    }
    slot->m_latency = 0;

    if (!(message->m_routeFlags & NET_PACKET_APPLICATION)
        && (message->m_routeFlags & NET_COMMAND_DROP)) {
        slot = &m_slots[message->m_routeSlot];
        if (!slot) {
            return false;
        }
    }
    CNetWireMsg wire;
    wire.m_prefix = message;
    return slot->ProcessPacket(senderId, wire.m_bytes, messageSize);
}

RVA(0x000bf7c0, 0x1b0)
b32 CMultiMgr::DispatchSystemMessage(LPDPMSG_GENERIC message, i32 messageSize) {
    if (!message) {
        return false;
    }
    switch (message->dwType) {
        case DPSYS_CREATEPLAYERORGROUP: {
            CNetWireMsg wire;
            wire.m_system = message;
            m_owner->HandlePlayerCreated(wire.m_playerCreated);
            return true;
        }
        case DPSYS_DESTROYPLAYERORGROUP: {
            CNetWireMsg wire;
            wire.m_system = message;
            if (wire.m_playerDestroyed->dwPlayerType == DPPLAYERTYPE_PLAYER) {
                i32 playerId = wire.m_playerDestroyed->dpId;
                m_owner->RemovePlayer(playerId);
                m_owner->ResetPlayerCommands(playerId);
                return true;
            }
            return true;
        }
        case DPSYS_SESSIONLOST:
            return m_owner->HandleSystemMessage(message, messageSize);
        case DPSYS_HOST:
            return m_owner->HandleSystemMessage(message, messageSize);
        default:
            return true;
    }
}

RVA(0x000bf9e0, 0xfe)
i32 CMultiMgr::SendMessages() {
    if (m_batchBuilt == false && (m_commandTick + 1) % m_commandPeriod == 0) {
        i32 batchSequence = m_sequence + 2;
        GruntRec* record = &m_commandRecords[batchSequence % 128];
        record->m_sequence = batchSequence;
        record->m_payloadLength = 0;
        record->m_entryCount = 0;
        record->m_checksum = ComputeChecksum();
        char* payload = record->m_payload;
        for (i32 commandTick = batchSequence * m_commandPeriod;
             commandTick < (batchSequence + 1) * m_commandPeriod;
             commandTick++) {
            CGruntzCommand* command = GetCommandAtTick(commandTick);
            if (command) {
                NoopSync(command);
                record->m_entryCount++;

                RecordBytes<GruntRec> recordBytes;
                recordBytes.m_rec = record;
                payload +=
                    command->EncodePacket(payload, recordBytes.m_chars - payload + sizeof(*record));
            }
        }
        m_owner->WriteTag("[end]\n");
        RecordBytes<GruntRec> recordBytes;
        recordBytes.m_rec = record;
        record->m_payloadLength =
            static_cast<i32>(payload - recordBytes.m_chars - offsetof(GruntRec, m_payload));
        m_batchBuilt = true;
    }
    i32 sentCount = SendNormalMessages();
    sentCount += SendDropMessages();
    return sentCount;
}

RVA(0x000bfb20, 0x1)
static void NoopSync(CGruntzCommand*) {}

RVA(0x000bfb40, 0xe2)
i32 CMultiMgr::SendDropMessages() {
    i32 count = 0;
    CMultiPlayer* source = m_slots;
    for (i32 sourceIndex = 0; sourceIndex < PLAYER_SLOT_COUNT; sourceIndex++, source++) {
        if (source && source->m_state == NETSLOT_ACTIVE && source->IsDraining()) {
            i32 firstSequence, lastSequence;
            source->GetRecordRange(&firstSequence, &lastSequence);
            for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
                CMultiPlayer* recipient = &m_slots[i];
                if (recipient && recipient->m_state == NETSLOT_ACTIVE
                    && recipient->IsDraining() == false) {
                    for (i32 sequence = firstSequence; sequence <= lastSequence; sequence++) {
                        GruntRec* record = source->FindRecord(sequence);
                        if (record) {

                            u8 flags = NET_COMMAND_DROP;
                            if (sequence == lastSequence) {
                                flags = NET_COMMAND_DROP | NET_COMMAND_DROP_LAST;
                            }
                            if (SendDropMessage(
                                    sequence,
                                    record,
                                    flags,
                                    sourceIndex,
                                    recipient->GetPlayer()->GetNetworkPlayerId()
                                )) {
                                count++;
                            }
                        }
                    }
                }
            }
        }
    }
    return count;
}

RVA(0x000bfc70, 0x9c)
b32 CMultiMgr::SendDropMessage(
    i32 sequence,
    GruntRec* record,
    u8 flags,
    i32 sourceSlot,
    i32 recipientId
) {
    if (!record) {
        return false;
    }
    if (sequence < 0) {
        return true;
    }
    g_sendDropMsg.m_flags = flags;
    g_sendDropMsg.m_sequence = sequence;
    g_sendDropMsg.m_slot = static_cast<unsigned char>(sourceSlot);
    g_sendDropMsg.m_checksum = record->m_checksum;
    g_sendDropMsg.m_entryCount = record->m_entryCount;
    memcpy(g_sendDropMsg.m_payload, record->m_payload, record->m_payloadLength);

    i32 result = m_netMgr->SendById(
        m_localPlayer->GetPlayerId(),
        recipientId,
        0,
        &g_sendDropMsg,
        record->m_payloadLength + offsetof(NetDropMsg, m_payload)
    );
    return result == DP_OK;
}

RVA(0x000bfd40, 0x116)
i32 CMultiMgr::SendNormalMessages() {
    i32 count = 0;
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_slots[i];
        if (slot && slot->m_state == NETSLOT_ACTIVE && slot->IsDraining() == false) {
            i32 candidateSequence = m_sequence + 2;
            if (m_batchBuilt == false && (m_commandTick + 1) % m_commandPeriod == 0) {
                if (SendNormalMessage(slot, candidateSequence)) {
                    count++;
                }
            }
            candidateSequence = m_sequence + 1;
            if (slot->m_peerWindowBase < candidateSequence
                && !slot->IsAdvance(slot->PeerReceivedAhead(), candidateSequence)) {
                if (SendNormalMessage(slot, candidateSequence)) {
                    count++;
                }
            }
            candidateSequence = m_sequence;
            if (slot->m_peerWindowBase < candidateSequence
                && !slot->IsAdvance(slot->PeerReceivedAhead(), candidateSequence)) {
                if (SendNormalMessage(slot, candidateSequence)) {
                    count++;
                }
            }
            candidateSequence = m_sequence - 1;
            if (slot->m_peerWindowBase < candidateSequence
                && !slot->IsAdvance(slot->PeerReceivedAhead(), candidateSequence)) {
                if (SendNormalMessage(slot, candidateSequence)) {
                    count++;
                }
            }
            candidateSequence = m_sequence - 2;
            if (slot->m_peerWindowBase < candidateSequence
                && !slot->IsAdvance(slot->PeerReceivedAhead(), candidateSequence)) {
                if (SendNormalMessage(slot, candidateSequence)) {
                    count++;
                }
            }
        }
    }
    return count;
}

RVA(0x000bfeb0, 0xfa)
b32 CMultiMgr::SendNormalMessage(CMultiPlayer* slot, i32 sequence) {
    if (!slot) {
        return false;
    }
    if (sequence < 0) {
        return true;
    }
    unsigned char flags = 0;
    i32 baseSeq = slot->GetContiguousSequence();
    if (slot->IsAdvance(slot->ReceivedAhead(), baseSeq + 2)) {
        flags = NET_COMMAND_ADVANCE_2;
    }
    if (slot->IsAdvance(slot->ReceivedAhead(), baseSeq + 3)) {
        flags |= NET_COMMAND_ADVANCE_3;
    }
    GruntRec* entry = &m_commandRecords[sequence % 128];
    g_sendNormalMsg.m_flags = flags;
    g_sendNormalMsg.m_sequence = sequence;
    g_sendNormalMsg.m_windowBase = slot->GetContiguousSequence();
    g_sendNormalMsg.m_checksum = entry->m_checksum;
    g_sendNormalMsg.m_entryCount = entry->m_entryCount;
    memcpy(g_sendNormalMsg.m_payload, entry->m_payload, entry->m_payloadLength);

    i32 status = m_netMgr->SendById(
        m_localPlayer->GetPlayerId(),
        slot->GetPlayer()->GetNetworkPlayerId(),
        0,
        &g_sendNormalMsg,
        entry->m_payloadLength + offsetof(NetNormalMsg, m_payload)
    );
    return status == DP_OK;
}

RVA(0x000bfff0, 0x5d)
CMultiPlayer* CMultiMgr::AddPlayer(i32 index, i32 state) {
    if (index < 0 || index >= PLAYER_SLOT_COUNT) {
        return NULL;
    }
    CMultiPlayer* slot = &m_slots[index];
    if (slot == NULL) {
        return NULL;
    }
    slot->Term();
    return slot->Init(m_owner, &m_mgr->GetPlayer(index), state) ? slot : NULL;
}

RVA(0x000c0070, 0x15)
void CMultiMgr::KeepEveryoneAlive() {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        m_slots[i].m_latency = 0;
    }
}

RVA(0x000c00a0, 0x31)
CMultiPlayer* CMultiMgr::FindSlotByPlayerId(i32 playerId) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        if (m_slots[i].GetPlayer()->GetNetworkPlayerId() == playerId) {
            return &m_slots[i];
        }
    }
    return NULL;
}

RVA(0x000c00f0, 0xaf)
void CMultiMgr::CheckDroppedPlayers() {
    i32 drainingCount = 0;
    i32 activeCount = 0;
    CMultiPlayer* base = m_slots;
    {
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CMultiPlayer* slot = &m_slots[i];
            if (slot) {
                NetSlotState state = slot->m_state;
                if (state == NETSLOT_ACTIVE && slot->IsDraining()) {
                    drainingCount++;
                }
                if (state == NETSLOT_ACTIVE && slot->IsDraining() == false) {
                    activeCount++;
                }
            }
        }
    }
    if (activeCount == 0) {
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CMultiPlayer* slot = &m_slots[i];
            if (slot && slot->m_state == NETSLOT_ACTIVE) {
                slot->Reset();
                CPlayerSlot* player = slot->GetPlayer();
                slot->m_state = NETSLOT_DONE;
                player->m_dropped = true;
            }
        }
    } else if (drainingCount != 0) {
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CMultiPlayer* slot = &m_slots[i];
            if (slot && slot->m_state == NETSLOT_ACTIVE && slot->IsDraining()
                && m_sequence > slot->m_drainSequence + 2) {
                slot->Reset();
                CPlayerSlot* player = slot->GetPlayer();
                slot->m_state = NETSLOT_DONE;
                player->m_dropped = true;
            }
        }
    }
}

RVA(0x000c01d0, 0x8c)
b32 CMultiMgr::AdvanceFrame() {
    i32 nextTick = m_commandTick + 1;
    i32 nextSeq = m_sequence + 1;
    if (nextTick % m_commandPeriod != 0) {
        m_commandTick = nextTick;
        return true;
    }
    CheckDroppedPlayers();
    if (!ReadyForSequence(nextSeq)) {
        return false;
    }
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_slots[i];
        if (slot && slot->m_state == NETSLOT_ACTIVE && slot->IsDraining() == false) {
            slot->RemoveRecord(m_sequence - 4);
        }
    }
    m_commandTick = nextTick;
    m_sequence = nextSeq;
    m_batchBuilt = false;
    return true;
}

RVA(0x000c0290, 0x63)
b32 CMultiMgr::ReadyForSequence(i32 sequence) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_slots[i];
        if (slot != NULL) {
            if (slot->m_state == NETSLOT_ACTIVE && !slot->IsDraining()) {
                if (!slot->HasReceivedThrough(sequence)) {
                    return false;
                }
            } else if (slot->m_state == NETSLOT_ACTIVE && slot->IsDraining()) {
                if (!slot->DrainAcknowledged()) {
                    return false;
                }
                if (slot->m_drainSequence != slot->GetContiguousSequence()) {
                    return false;
                }
            }
        }
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000c0320, 0x37)
b32 CMultiMgr::AllPeerWindowsReached(i32 sequence) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_slots[i];
        if (slot != NULL && slot->m_state == NETSLOT_ACTIVE && slot->IsDraining() == false
            && slot->m_peerWindowBase < sequence) {
            return false;
        }
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000c0370, 0x28)
void CMultiMgr::RecordSequenceForAllSlots(i32 sequence) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_slots[i];
        if (slot->m_state == NETSLOT_ACTIVE) {
            slot->RecordReceivedSequence(sequence);
        }
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000c03b0, 0x28)
void CMultiMgr::RecordPeerWindowForAllSlots(i32 sequence) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_slots[i];
        if (slot->m_state == NETSLOT_ACTIVE) {
            slot->RecordPeerWindowBase(sequence);
        }
    }
}

RVA(0x000c03f0, 0x29)
void CMultiMgr::ScheduleCommand(CGruntzCommand* command, u8 tickOffset) {
    m_commandByTick[(m_commandTick + tickOffset) % 128] = command;
}

RVA(0x000c0430, 0x1f)
CGruntzCommand* CMultiMgr::GetCommandAtTick(i32 commandTick) {
    return m_commandByTick[(commandTick & 0xff) % 128];
}

RVA(0x000c0460, 0x2e)
CMultiPlayer* CMultiMgr::GetDeadPlayer(unsigned long latencyThreshold) {

    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_slots[i];
        if (slot && slot->m_state == NETSLOT_ACTIVE && slot->IsDraining() == false
            && static_cast<u32>(slot->m_latency) > latencyThreshold) {
            return slot;
        }
    }
    return NULL;
}

RVA(0x000c04a0, 0x37)
b32 CMultiMgr::IsEveryoneAlive(unsigned long latencyLimit) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_slots[i];
        if (slot != NULL && slot->m_state == NETSLOT_ACTIVE && slot->IsDraining() == false
            && static_cast<u32>(slot->m_latency) > latencyLimit) {
            return false;
        }
    }
    return true;
}

RVA(0x000c04f0, 0x7c)
b32 CMultiMgr::VerifyChecksums() {
    i32 sequence = m_sequence - 2;
    GruntRec* expected = &m_commandRecords[sequence % 128];
    if (expected != NULL) {
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CMultiPlayer* slot = &m_slots[i];
            if (slot != NULL && slot->m_state == NETSLOT_ACTIVE && slot->IsDraining() == false) {
                GruntRec* received = slot->FindRecord(sequence);
                if (received != NULL && received->m_checksum != expected->m_checksum) {
                    return false;
                }
            }
        }
    }
    return true;
}

RVA(0x000c0590, 0x21c)
i32 CMultiMgr::ComputeChecksum() {
    i32 sum = 0;
    for (i32 player = 0; player < PLAYER_SLOT_COUNT; player++) {
        for (i32 g = 0; g < TM_UNITS_PER_PLAYER; g++) {
            CGrunt* grunt = m_owner->Mgr()->m_triggerMgr->UnitAt(player, g);
            if (grunt != NULL) {
                sum += IDX(grunt->m_facing.m_direction) + grunt->GetStamina()
                       + grunt->GetToyTimePercent() + grunt->GetHealth()
                       + grunt->GetSpriteObject()->m_screenY
                       + grunt->GetSpriteObject()->GetSortKey()
                       + grunt->GetSpriteObject()->m_screenX + grunt->LastTilePx().m_x
                       + grunt->LastTilePx().m_y;

                PickupType carried = grunt->GetActivePickupType();
                PickupType effective = grunt->ResolveEquippedToolType(carried);
                sum += IDX(grunt->GetCarriedToyType()) + grunt->IsEntranceCommitted()
                       + grunt->IsBusy() + grunt->m_daFlag + IDX(effective);

                i32 priority;
                PRIO(priority, carried);

                sum += grunt->GetArrivalAction() + grunt->m_neighborScanEnabled
                       + grunt->m_attackWindupActive + grunt->IsAttackQueued() + grunt->m_inCombat
                       + static_cast<i32>(g_frameTime) + priority;
                sum += rand();
            }
        }
    }
    return sum;
}
