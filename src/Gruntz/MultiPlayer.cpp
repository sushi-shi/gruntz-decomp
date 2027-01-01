#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/MultiPlayer.h>

#include <Gruntz/CommandMgr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntzCommand.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Multi.h>
#include <Gruntz/MultiMgr.h>
#include <Gruntz/NetPackets.h>
#include <Gruntz/PickupType.h>
#include <Ints.h>
#include <Pix16.h>
#include <RezMgr/rezmgr.h>

#include <dplay.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

DATA(0x0024b6a0)
char g_advanceNum[0x10];

DATA(0x0024b6b0)
char g_advanceListBuffer[0x40];

RVA(0x000c0b10, 0x72)
b32 CMultiPlayer::Init(CMulti* owner, CPlayerSlot* player, i32 state) {
    if (player == NULL) {
        return false;
    }
    if (owner == NULL) {
        return false;
    }
    m_state = static_cast<NetSlotState>(state);
    m_dropping = false;
    m_dropNetFrame = 0;
    m_player = player;
    m_msSinceMessage = 0;
    m_readyNetFrame = 0;
    m_ackNetFrame = 0;
    m_owner = owner;
    ClearNetFrameState();
    return true;
}

RVA(0x000c0bb0, 0x47)
void CMultiPlayer::Term() {
    m_state = NETSLOT_EMPTY;
    m_dropping = false;
    m_dropNetFrame = 0;
    m_player = NULL;
    m_msSinceMessage = 0;
    m_readyNetFrame = 0;
    m_ackNetFrame = 0;
    m_owner = NULL;
    ClearNetFrameState();
}

RVA(0x000c0c20, 0x3f)
void CMultiPlayer::Reset() {
    m_dropping = false;
    m_dropNetFrame = 0;
    m_msSinceMessage = 0;
    m_readyNetFrame = 0;
    m_ackNetFrame = 0;
    ClearNetFrameState();
}

RVA(0x000c0c70, 0x20f)
b32 CMultiPlayer::ProcessMsg(unsigned long playerId, u8* packet, unsigned long packetSize) {
    if (packet == NULL) {
        return false;
    }
    u8* start = packet;
    u8 flags = *packet++;
    b32 isDropPacket = (flags & NET_COMMAND_DROP) != 0;
    if (m_state != NETSLOT_REMOTE) {
        return true;
    }
    if (flags & NET_PACKET_APPLICATION) {
        return m_owner->ProcessMessage(m_player->GetNetworkPlayerId(), start, packetSize);
    }
    if (!isDropPacket && m_dropping) {
        return true;
    }
    if (isDropPacket && !m_dropping) {
        return true;
    }

    packetSize--;
    if (isDropPacket) {
        packet++;
        packetSize--;
    }

    i32* words = reinterpret_cast<i32*>(packet); // byte-evidenced: a second pointer
    i32 netFrame = *words++;
    packetSize -= sizeof(netFrame);
    i32 ackNetFrame = *words++;
    packetSize -= sizeof(ackNetFrame);
    u32* unsignedWords = reinterpret_cast<u32*>(words); // byte-evidenced: a third
    u32 syncCRC = *unsignedWords++;
    packetSize -= sizeof(syncCRC);
    packet = reinterpret_cast<u8*>(unsignedWords);
    u8 commandCount = *packet++;
    packetSize--;

    if (m_dropping && isDropPacket) {
        CMultiPlayer* slot = m_owner->MultiMgr()->FindPlayerById(playerId);
        if (slot == NULL) {
            return false;
        }
        i32 ackPlayerIndex = slot->GetPlayer()->GetPlayerIndex();
        if (flags & NET_COMMAND_DROP_LAST) {
            m_dropAcks[ackPlayerIndex & 0xff] = true;
            if (netFrame > m_dropNetFrame) {
                m_dropNetFrame = netFrame;
            }
        }
    }

    SetNetFrameAck(ackNetFrame);
    if (flags & NET_COMMAND_ADVANCE_2) {
        AddAdvance(AckAdvance(), ackNetFrame + 2);
        // Retail bug: SendNormalMessage may set both flags, and then the second one is passed over
        // here. The frame it names is sent again for nothing.
    } else if (flags & NET_COMMAND_ADVANCE_3) {
        AddAdvance(AckAdvance(), ackNetFrame + 3);
    }
    RemoveAdvance(AckAdvance(), ackNetFrame + 1);

    if (IsNetFrameReady(netFrame)) {
        return true;
    }
    if (IsAdvance(ReadyAdvance(), netFrame)) {
        return true;
    }
    SetNetFrameReady(netFrame);

    NetFrame* frame = AllocateNetFrame(false);
    frame->m_commandCount = commandCount;
    frame->m_syncCRC = syncCRC;
    frame->m_netFrame = netFrame;
    frame->m_payloadLength = packetSize;
    // Retail bug: nobody checks the length the packet came with. One that is too short has gone
    // below zero above, and one that is too long runs over the end of the frame.
    memcpy(frame->m_payload, packet, packetSize);
    AddNetFrame(frame);

    for (i32 i = 0; i < commandCount; i++) {
        u8 commandKind = *packet;
        if (commandKind & IDX(COMMAND_RECORD_SINGLE)) {
            CGruntzSingleCommand* command = CGruntzSingleCommand::GetFreeCommand();
            i32 consumed = command->In(packet, packetSize);
            command->SetSubmitFlags(COMMAND_SUBMIT_SCHEDULED);
            packetSize -= consumed;
            packet += consumed;
            m_owner->Mgr()->GetCommandMgr()->AddCommand(false, command);
        } else if (commandKind & IDX(COMMAND_RECORD_MULTI)) {
            CGruntzMultiCommand* command = CGruntzMultiCommand::GetFreeCommand();
            i32 consumed = command->In(packet, packetSize);
            command->SetSubmitFlags(COMMAND_SUBMIT_SCHEDULED);
            packetSize -= consumed;
            packet += consumed;
            m_owner->Mgr()->GetCommandMgr()->AddCommand(false, command);
        }
    }
    return true;
}

RVA(0x000c0f10, 0x6e)
void CMultiPlayer::SetNetFrameReady(i32 netFrame) {
    if (GetReadyNetFrame() + 1 == netFrame) {
        RemoveAdvance(ReadyAdvance(), GetReadyNetFrame());
        m_readyNetFrame++;
        while (IsAdvance(ReadyAdvance(), GetReadyNetFrame() + 1)) {
            m_readyNetFrame++;
            RemoveAdvance(ReadyAdvance(), GetReadyNetFrame());
        }
    } else {
        AddAdvance(ReadyAdvance(), netFrame);
    }
}

RVA(0x000c0fa0, 0x11)
void CMultiPlayer::SetNetFrameAck(i32 netFrame) {
    if (netFrame > m_ackNetFrame) {
        m_ackNetFrame = netFrame;
    }
}

RVA(0x000c0fd0, 0x24)
b32 CMultiPlayer::IsAdvance(i32* advance, i32 netFrame) {
    for (i32 i = 0; i < NET_ADVANCE_COUNT; i++) {
        if (netFrame == advance[i]) {
            return true;
        }
    }
    return false;
}

RVA(0x000c1010, 0x32)
void CMultiPlayer::AddAdvance(i32* advance, i32 netFrame) {
    if (IsAdvance(advance, netFrame)) {
        return;
    }
    for (i32 i = 0; i < NET_ADVANCE_COUNT; i++) {
        if (advance[i] == NET_ADVANCE_NONE) {
            advance[i] = netFrame;
            return;
        }
    }
}

RVA(0x000c1060, 0x29)
void CMultiPlayer::RemoveAdvance(i32* advance, i32 netFrame) {
    for (i32 i = 0; i < NET_ADVANCE_COUNT; i++) {
        if (netFrame == advance[i]) {
            advance[i] = NET_ADVANCE_NONE;
            return;
        }
    }
}

RVA(0x000c10a0, 0x12)
void CMultiPlayer::ClearAdvance(i32* advance) {

    for (i32 i = 0; i < NET_ADVANCE_COUNT; i++) {
        advance[i] = NET_ADVANCE_NONE;
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000c10d0, 0x7c)
char* CMultiPlayer::AdvanceToString(i32* advance) {
    g_advanceListBuffer[0] = '\0';
    for (i32 i = 0; i < NET_ADVANCE_COUNT; i++) {
        if (advance[i] != NET_ADVANCE_NONE) {
            wsprintfA(g_advanceNum, "%d,", advance[i]);
            strcat(g_advanceListBuffer, g_advanceNum);
        }
    }
    return g_advanceListBuffer;
}

RVA(0x000c1170, 0x26)
void CMultiPlayer::AddNetFrame(NetFrame* frame) {
    if (frame != NULL && FindNetFrame(frame->m_netFrame) == NULL) {
        m_netFrames.AddTail(frame);
    }
}

RVA(0x000c11b0, 0x55)
void CMultiPlayer::RemoveNetFrame(i32 netFrame) {
    POSITION pos = m_netFrames.GetHeadPosition();
    while (pos != NULL) {
        NetFrame* frame = static_cast<NetFrame*>(m_netFrames.GetNext(pos));
        if (netFrame == frame->m_netFrame) {
            if (pos != NULL) {

                m_netFrames.GetPrev(pos);
                m_netFrames.RemoveAt(pos);
            } else {
                m_netFrames.RemoveTail();
            }
            RecycleNetFrame(frame);
            return;
        }
    }
}

RVA(0x000c1230, 0x55)
void CMultiPlayer::GetNetFrameExtents(i32* minimum, i32* maximum) {
    if (minimum == NULL) {
        return;
    }
    if (maximum == NULL) {
        return;
    }
    *maximum = -INT_MAX;
    *minimum = INT_MAX;
    POSITION pos = m_netFrames.GetHeadPosition();
    if (pos == NULL) {
        *maximum = 0;
        *minimum = 0;
        return;
    }
    do {
        NetFrame* frame = static_cast<NetFrame*>(m_netFrames.GetNext(pos));
        if (frame->m_netFrame > *maximum) {
            *maximum = frame->m_netFrame;
        }
        if (frame->m_netFrame < *minimum) {
            *minimum = frame->m_netFrame;
        }
    } while (pos != NULL);
}

RVA(0x000c12b0, 0x1f)
NetFrame* CMultiPlayer::FindNetFrame(i32 netFrame) {
    POSITION pos = m_netFrames.GetHeadPosition();
    while (pos != NULL) {
        NetFrame* frame = static_cast<NetFrame*>(m_netFrames.GetNext(pos));
        if (netFrame == frame->m_netFrame) {
            return frame;
        }
    }
    return NULL;
}

RVA(0x000c12e0, 0x2c)
void CMultiPlayer::ClearNetFrames() {
    while (!m_netFrames.IsEmpty()) {
        NetFrame* frame = static_cast<NetFrame*>(m_netFrames.RemoveHead());
        if (frame != NULL) {
            RecycleNetFrame(frame);
        }
    }
}

RVA(0x000c1320, 0x4a)
b32 CMultiPlayer::IsDropAcknowledged() {
    if (m_owner == NULL) {
        return false;
    }
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_owner->MultiMgr()->m_players[i];
        if (slot != NULL && slot->m_state == NETSLOT_REMOTE && slot->IsDropping() == false
            && m_dropAcks[i] == false) {
            return false;
        }
    }
    return true;
}

RVA(0x000c1390, 0x15)
void CMultiPlayer::Drop() {
    if (m_dropping == false) {
        m_dropping = true;
        m_dropNetFrame = m_readyNetFrame;
    }
}
