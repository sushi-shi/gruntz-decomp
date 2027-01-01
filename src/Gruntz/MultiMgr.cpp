#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/MultiMgr.h>

#include <Gruntz/CommandMgr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntzCommand.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Multi.h>
#include <Gruntz/MultiPlayer.h>
#include <Gruntz/NetPackets.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/ScanGridMacros.h>
#include <Ints.h>
#include <NetMgr/NetMgr.h>
#include <Pix16.h>
#include <RezMgr/rezmgr.h>

#include <dplay.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

DATA(0x00249858)
u8 g_gameRecvBuf[NET_RECEIVE_BUFFER_BYTES];
DATA(0x0024a058)
NetNormalMsg g_sendNormalMsg;
DATA(0x0024a8a8)
NetDropMsg g_sendDropMsg;

RVA_DYNINIT(0x000beef0, 0xa, s_freeList)
RVA_DYNINIT(0x000bef10, 0xd, s_freeList)
RVA_DYNINIT(0x000bef30, 0xe, s_freeList)
RVA_DYNINIT(0x000bef50, 0x1f, s_freeList)
DATA(0x0024aca8)
CPtrList NetFrame::s_freeList(10);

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
    m_cmdDelay = owner->GetCmdDelay();
    return true;
}

RVA(0x000bf000, 0xd5)
void CMultiMgr::Term() {
    m_mgr = NULL;
    m_owner = NULL;
    m_netMgr = NULL;
    m_localPlayer = NULL;
    m_gameFrame = 0;
    m_netFrameBuilt = false;
    m_netFrame = 0;
    m_cmdDelay = 1;
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_players[i];
        slot->m_dropping = false;
        slot->m_dropNetFrame = 0;
        slot->SetState(NETSLOT_EMPTY);
        slot->m_player = NULL;
        slot->SetMsSinceMessage(0);
        slot->m_readyNetFrame = 0;
        slot->m_ackNetFrame = 0;
        slot->m_owner = NULL;
        slot->ClearNetFrames();
        slot->Clear();
        slot->ClearAdvance(slot->ReadyAdvance());
        slot->ClearAdvance(slot->AckAdvance());
    }
    for (i32 j = 0; j < NET_FRAME_RING; j++) {
        m_frameCommands[j] = NULL;
    }
    for (i32 k = 0; k < NET_FRAME_RING; k++) {
        m_netFrames[k].m_netFrame = 0;
        m_netFrames[k].m_commandCount = 0;
        m_netFrames[k].m_payloadLength = 0;
        m_netFrames[k].m_syncCRC = 0;
    }
    CPtrList& freeList = NetFrame::s_freeList;
    while (!freeList.IsEmpty()) {
        NetFrame* p = static_cast<NetFrame*>(freeList.RemoveTail());
        if (p) {
            delete p;
        }
    }
}

RVA(0x000bf120, 0x11)
void CMultiPlayer::Clear() {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        m_dropAcks[i] = false;
    }
}

RVA(0x000bf150, 0x58)
void CMultiMgr::Reset() {
    m_gameFrame = 0;
    m_netFrameBuilt = false;
    m_netFrame = 0;
    i32 i;
    for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
        m_players[i].Reset();
    }

    for (i = 0; i < NET_FRAME_RING; i++) {
        m_frameCommands[i] = NULL;
    }
    for (i = 0; i < NET_FRAME_RING; i++) {
        m_netFrames[i].m_netFrame = 0;
        m_netFrames[i].m_commandCount = 0;
        m_netFrames[i].m_payloadLength = 0;
        m_netFrames[i].m_syncCRC = 0;
    }
}

// @early-stop
RVA(0x000bf1d0, 0x2a4)
void CMultiMgr::DisplayDebugInfo() {
    char szLine[0x100] = "";

    CString info("crc info for all gruntz:\n------------------------\n");

    for (i32 player = 0; player < PLAYER_SLOT_COUNT; player++) {
        for (i32 g = 0; g < TM_UNITS_PER_PLAYER; g++) {

            CGrunt* grunt = m_owner->Mgr()->GetGruntMgr()->UnitAt(player, g);
            if (grunt == NULL) {
                continue;
            }
            i32 rnd = rand();
            PickupType type = grunt->GetActivePickupType();
            i32 wp = WeaponPriority(type);
            b32 da = grunt->GetDaFlag();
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
                grunt->IsInCombat(),
                grunt->IsAttackQueued(),
                grunt->GetArrivalAction(),
                grunt->IsAttackWindupActive(),
                grunt->IsNeighborScanEnabled(),
                rnd
            );
            info += "\n";
            info += szLine;
        }
    }
    m_owner->DisplayError(static_cast<const char*>(info), 0);
}

RVA(0x000bf530, 0x3b)
NetFrame* AllocateNetFrame(b32 clear) {
    CPtrList& freeList = NetFrame::s_freeList;
    if (freeList.GetCount()) {
        NetFrame* frame = static_cast<NetFrame*>(freeList.RemoveTail());
        if (clear) {
            memset(frame, 0, sizeof(NetFrame));
        }
        return frame;
    }
    return new NetFrame;
}

RVA(0x000bf580, 0x10)
void RecycleNetFrame(NetFrame* frame) {
    NetFrame::s_freeList.AddTail(frame);
}

RVA(0x000bf5a0, 0x110)
i32 CMultiMgr::ReceiveMessages(unsigned long elapsedMs) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        if (m_players[i].GetState() == NETSLOT_REMOTE) {
            m_players[i].m_msSinceMessage += elapsedMs;
        }
    }

    HRESULT status = DP_OK;
    i32 availableCount = m_netMgr->GetMessageCount(m_localPlayer);

    DPID senderId = 0;
    DWORD messageSize = sizeof(g_gameRecvBuf);
    i32 received = 0;
    while (status == DP_OK && availableCount > 0 && m_owner->IsPollAborted() == false) {
        messageSize = sizeof(g_gameRecvBuf);
        status = m_netMgr->ReceiveMessage(&senderId, m_localPlayer, g_gameRecvBuf, &messageSize);
        if (status == DP_OK) {
            availableCount--;
            received++;
            if (senderId != m_localPlayer->GetPlayerId()) {
                ProcessMessage(senderId, g_gameRecvBuf, messageSize);
            }
        }
    }
    return received;
}

RVA(0x000bf700, 0x82)
b32 CMultiMgr::ProcessMessage(unsigned long senderId, void* message, unsigned long messageSize) {
    if (!message) {
        return false;
    }
    if (senderId == 0) {
        return ProcessSystemMessage(message, messageSize);
    }
    CMultiPlayer* slot = FindPlayerById(senderId);
    if (!slot) {
        return false;
    }
    slot->SetMsSinceMessage(0);

    NetDropMsg* dropMsg = static_cast<NetDropMsg*>(message);
    if (!(dropMsg->m_flags & NET_PACKET_APPLICATION) && (dropMsg->m_flags & NET_COMMAND_DROP)) {
        // Retail bug: the number comes out of the packet and is not held against the four players
        // there are.
        slot = &m_players[dropMsg->m_slot];
        if (!slot) {
            return false;
        }
    }
    return slot->ProcessMsg(senderId, static_cast<u8*>(message), messageSize);
}

RVA(0x000bf7c0, 0x1b0)
b32 CMultiMgr::ProcessSystemMessage(void* message, unsigned long messageSize) {
    if (!message) {
        return false;
    }
    switch (static_cast<LPDPMSG_GENERIC>(message)->dwType) {
        case DPSYS_CREATEPLAYERORGROUP:
            m_owner->HandlePlayerCreated(static_cast<LPDPMSG_CREATEPLAYERORGROUP>(message));
            return true;
        case DPSYS_DESTROYPLAYERORGROUP: {
            LPDPMSG_DESTROYPLAYERORGROUP destroyed =
                static_cast<LPDPMSG_DESTROYPLAYERORGROUP>(message);
            if (destroyed->dwPlayerType == DPPLAYERTYPE_PLAYER) {
                i32 playerId = destroyed->dpId;
                m_owner->RemovePlayer(playerId);
                m_owner->ResetPlayerCommands(playerId);
                return true;
            }
            return true;
        }
        case DPSYS_SESSIONLOST:
            return m_owner->ProcessSystemMessage(message, messageSize);
        case DPSYS_HOST:
            return m_owner->ProcessSystemMessage(message, messageSize);
        default:
            return true;
    }
}

RVA(0x000bf9e0, 0xfe)
i32 CMultiMgr::SendMessages() {
    if (m_netFrameBuilt == false && (m_gameFrame + 1) % m_cmdDelay == 0) {
        i32 netFrame = m_netFrame + 2;
        NetFrame* frame = &m_netFrames[netFrame % NET_FRAME_RING];
        frame->m_netFrame = netFrame;
        frame->m_payloadLength = 0;
        frame->m_commandCount = 0;
        frame->m_syncCRC = CalcSyncCRC();
        u8* payload = frame->m_payload;
        for (i32 gameFrame = netFrame * m_cmdDelay; gameFrame < (netFrame + 1) * m_cmdDelay;
             gameFrame++) {
            CGruntzCommand* command = GetFrameCommand(gameFrame);
            if (command) {
                NoopSync(command);
                frame->m_commandCount++;

                payload +=
                    command->Out(payload, frame->m_payload + sizeof(frame->m_payload) - payload);
            }
        }
        m_owner->WriteTag("[end]\n");
        frame->m_payloadLength = payload - frame->m_payload;
        m_netFrameBuilt = true;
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
    CMultiPlayer* source = m_players;
    for (i32 sourceIndex = 0; sourceIndex < PLAYER_SLOT_COUNT; sourceIndex++, source++) {
        if (source && source->GetState() == NETSLOT_REMOTE && source->IsDropping()) {
            i32 firstNetFrame, lastNetFrame;
            source->GetNetFrameExtents(&firstNetFrame, &lastNetFrame);
            for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
                CMultiPlayer* recipient = &m_players[i];
                if (recipient && recipient->GetState() == NETSLOT_REMOTE
                    && recipient->IsDropping() == false) {
                    for (i32 netFrame = firstNetFrame; netFrame <= lastNetFrame; netFrame++) {
                        NetFrame* frame = source->FindNetFrame(netFrame);
                        if (frame) {

                            u8 flags = NET_COMMAND_DROP;
                            if (netFrame == lastNetFrame) {
                                flags = NET_COMMAND_DROP | NET_COMMAND_DROP_LAST;
                            }
                            if (SendDropMessage(
                                    netFrame,
                                    frame,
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
    i32 netFrame,
    NetFrame* frame,
    u8 flags,
    i32 droppedPlayerIndex,
    i32 recipientId
) {
    if (!frame) {
        return false;
    }
    if (netFrame < 0) {
        return true;
    }
    g_sendDropMsg.m_flags = flags;
    g_sendDropMsg.m_netFrame = netFrame;
    g_sendDropMsg.m_slot = static_cast<unsigned char>(droppedPlayerIndex);
    g_sendDropMsg.m_syncCRC = frame->m_syncCRC;
    g_sendDropMsg.m_commandCount = frame->m_commandCount;
    memcpy(g_sendDropMsg.m_payload, frame->m_payload, frame->m_payloadLength);

    HRESULT result = m_netMgr->SendById(
        m_localPlayer->GetPlayerId(),
        recipientId,
        0,
        &g_sendDropMsg,
        frame->m_payloadLength + offsetof(NetDropMsg, m_payload)
    );
    return result == DP_OK;
}

RVA(0x000bfd40, 0x116)
i32 CMultiMgr::SendNormalMessages() {
    i32 count = 0;
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_players[i];
        if (slot && slot->GetState() == NETSLOT_REMOTE && slot->IsDropping() == false) {
            i32 netFrame = m_netFrame + 2;
            // Retail bug: SendMessages has set m_netFrameBuilt just before it calls this, so this
            // is never true. The frame that is ready goes out one frame later than it could.
            if (m_netFrameBuilt == false && (m_gameFrame + 1) % m_cmdDelay == 0) {
                if (SendNormalMessage(slot, netFrame)) {
                    count++;
                }
            }
            netFrame = m_netFrame + 1;
            if (slot->GetAckNetFrame() < netFrame
                && !slot->IsAdvance(slot->AckAdvance(), netFrame)) {
                if (SendNormalMessage(slot, netFrame)) {
                    count++;
                }
            }
            netFrame = m_netFrame;
            if (slot->GetAckNetFrame() < netFrame
                && !slot->IsAdvance(slot->AckAdvance(), netFrame)) {
                if (SendNormalMessage(slot, netFrame)) {
                    count++;
                }
            }
            netFrame = m_netFrame - 1;
            if (slot->GetAckNetFrame() < netFrame
                && !slot->IsAdvance(slot->AckAdvance(), netFrame)) {
                if (SendNormalMessage(slot, netFrame)) {
                    count++;
                }
            }
            netFrame = m_netFrame - 2;
            if (slot->GetAckNetFrame() < netFrame
                && !slot->IsAdvance(slot->AckAdvance(), netFrame)) {
                if (SendNormalMessage(slot, netFrame)) {
                    count++;
                }
            }
        }
    }
    return count;
}

RVA(0x000bfeb0, 0xfa)
b32 CMultiMgr::SendNormalMessage(CMultiPlayer* slot, i32 netFrame) {
    if (!slot) {
        return false;
    }
    if (netFrame < 0) {
        return true;
    }
    unsigned char flags = 0;
    i32 readyNetFrame = slot->GetReadyNetFrame();
    if (slot->IsAdvance(slot->ReadyAdvance(), readyNetFrame + 2)) {
        flags = NET_COMMAND_ADVANCE_2;
    }
    if (slot->IsAdvance(slot->ReadyAdvance(), readyNetFrame + 3)) {
        flags |= NET_COMMAND_ADVANCE_3;
    }
    NetFrame* frame = &m_netFrames[netFrame % NET_FRAME_RING];
    g_sendNormalMsg.m_flags = flags;
    g_sendNormalMsg.m_netFrame = netFrame;
    g_sendNormalMsg.m_ackNetFrame = slot->GetReadyNetFrame();
    g_sendNormalMsg.m_syncCRC = frame->m_syncCRC;
    g_sendNormalMsg.m_commandCount = frame->m_commandCount;
    memcpy(g_sendNormalMsg.m_payload, frame->m_payload, frame->m_payloadLength);

    HRESULT status = m_netMgr->SendById(
        m_localPlayer->GetPlayerId(),
        slot->GetPlayer()->GetNetworkPlayerId(),
        0,
        &g_sendNormalMsg,
        frame->m_payloadLength + offsetof(NetNormalMsg, m_payload)
    );
    return status == DP_OK;
}

RVA(0x000bfff0, 0x5d)
CMultiPlayer* CMultiMgr::AddPlayer(i32 index, i32 state) {
    if (index < 0 || index >= PLAYER_SLOT_COUNT) {
        return NULL;
    }
    CMultiPlayer* slot = &m_players[index];
    if (slot == NULL) {
        return NULL;
    }
    slot->Term();
    return slot->Init(m_owner, &m_mgr->GetPlayer(index), state) ? slot : NULL;
}

RVA(0x000c0070, 0x15)
void CMultiMgr::SetEveryoneLagTime() {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        m_players[i].SetMsSinceMessage(0);
    }
}

RVA(0x000c00a0, 0x31)
CMultiPlayer* CMultiMgr::FindPlayerById(i32 playerId) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        if (m_players[i].GetPlayer()->GetNetworkPlayerId() == playerId) {
            return &m_players[i];
        }
    }
    return NULL;
}

RVA(0x000c00f0, 0xaf)
void CMultiMgr::CheckDroppedPlayers() {
    i32 drainingCount = 0;
    i32 activeCount = 0;
    CMultiPlayer* base = m_players;
    {
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CMultiPlayer* slot = &m_players[i];
            if (slot) {
                NetSlotState state = slot->GetState();
                if (state == NETSLOT_REMOTE && slot->IsDropping()) {
                    drainingCount++;
                }
                if (state == NETSLOT_REMOTE && slot->IsDropping() == false) {
                    activeCount++;
                }
            }
        }
    }
    if (activeCount == 0) {
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CMultiPlayer* slot = &m_players[i];
            if (slot && slot->GetState() == NETSLOT_REMOTE) {
                slot->Reset();
                CPlayerSlot* player = slot->GetPlayer();
                slot->SetState(NETSLOT_INACTIVE);
                player->SetDropped(true);
            }
        }
    } else if (drainingCount != 0) {
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CMultiPlayer* slot = &m_players[i];
            if (slot && slot->GetState() == NETSLOT_REMOTE && slot->IsDropping()
                && m_netFrame > slot->GetDropNetFrame() + 2) {
                slot->Reset();
                CPlayerSlot* player = slot->GetPlayer();
                slot->SetState(NETSLOT_INACTIVE);
                player->SetDropped(true);
            }
        }
    }
}

RVA(0x000c01d0, 0x8c)
b32 CMultiMgr::AdvanceFrame() {
    i32 nextGameFrame = m_gameFrame + 1;
    i32 nextNetFrame = m_netFrame + 1;
    if (nextGameFrame % m_cmdDelay != 0) {
        m_gameFrame = nextGameFrame;
        return true;
    }
    CheckDroppedPlayers();
    if (!IsEveryoneNetFrameReady(nextNetFrame)) {
        return false;
    }
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_players[i];
        if (slot && slot->GetState() == NETSLOT_REMOTE && slot->IsDropping() == false) {
            slot->RemoveNetFrame(m_netFrame - 4);
        }
    }
    m_gameFrame = nextGameFrame;
    m_netFrame = nextNetFrame;
    m_netFrameBuilt = false;
    return true;
}

RVA(0x000c0290, 0x63)
b32 CMultiMgr::IsEveryoneNetFrameReady(i32 netFrame) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_players[i];
        if (slot != NULL) {
            if (slot->GetState() == NETSLOT_REMOTE && !slot->IsDropping()) {
                if (!slot->IsNetFrameReady(netFrame)) {
                    return false;
                }
            } else if (slot->GetState() == NETSLOT_REMOTE && slot->IsDropping()) {
                if (!slot->IsDropAcknowledged()) {
                    return false;
                }
                if (slot->GetDropNetFrame() != slot->GetReadyNetFrame()) {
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
b32 CMultiMgr::IsEveryoneNetFrameAck(i32 netFrame) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_players[i];
        if (slot != NULL && slot->GetState() == NETSLOT_REMOTE && slot->IsDropping() == false
            && slot->GetAckNetFrame() < netFrame) {
            return false;
        }
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000c0370, 0x28)
void CMultiMgr::SetEveryoneNetFrameReady(i32 netFrame) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_players[i];
        if (slot->GetState() == NETSLOT_REMOTE) {
            slot->SetNetFrameReady(netFrame);
        }
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000c03b0, 0x28)
void CMultiMgr::SetEveryoneNetFrameAck(i32 netFrame) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_players[i];
        if (slot->GetState() == NETSLOT_REMOTE) {
            slot->SetNetFrameAck(netFrame);
        }
    }
}

RVA(0x000c03f0, 0x29)
void CMultiMgr::SetFrameCommand(CGruntzCommand* command, u8 frameOffset) {
    m_frameCommands[(m_gameFrame + frameOffset) % NET_FRAME_RING] = command;
}

RVA(0x000c0430, 0x1f)
CGruntzCommand* CMultiMgr::GetFrameCommand(u8 frame) {
    return m_frameCommands[frame % NET_FRAME_RING];
}

RVA(0x000c0460, 0x2e)
CMultiPlayer* CMultiMgr::GetDeadPlayer(unsigned long timeoutMs) {

    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_players[i];
        if (slot && slot->GetState() == NETSLOT_REMOTE && slot->IsDropping() == false
            && static_cast<u32>(slot->GetMsSinceMessage()) > timeoutMs) {
            return slot;
        }
    }
    return NULL;
}

RVA(0x000c04a0, 0x37)
b32 CMultiMgr::IsEveryoneAlive(unsigned long timeoutMs) {
    for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
        CMultiPlayer* slot = &m_players[i];
        if (slot != NULL && slot->GetState() == NETSLOT_REMOTE && slot->IsDropping() == false
            && static_cast<u32>(slot->GetMsSinceMessage()) > timeoutMs) {
            return false;
        }
    }
    return true;
}

RVA(0x000c04f0, 0x7c)
b32 CMultiMgr::CheckSyncCRC() {
    i32 netFrame = m_netFrame - 2;
    NetFrame* expected = &m_netFrames[netFrame % NET_FRAME_RING];
    if (expected != NULL) {
        for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CMultiPlayer* slot = &m_players[i];
            if (slot != NULL && slot->GetState() == NETSLOT_REMOTE && slot->IsDropping() == false) {
                NetFrame* received = slot->FindNetFrame(netFrame);
                if (received != NULL && received->m_syncCRC != expected->m_syncCRC) {
                    return false;
                }
            }
        }
    }
    return true;
}

RVA(0x000c0590, 0x21c)
unsigned long CMultiMgr::CalcSyncCRC() {
    u32 sum = 0;
    for (i32 player = 0; player < PLAYER_SLOT_COUNT; player++) {
        for (i32 g = 0; g < TM_UNITS_PER_PLAYER; g++) {
            CGrunt* grunt = m_owner->Mgr()->GetGruntMgr()->UnitAt(player, g);
            if (grunt != NULL) {
                sum += grunt->GetHealth();
                sum += grunt->GetSpriteObject()->m_screenX;
                sum += grunt->GetSpriteObject()->m_screenY;
                sum += grunt->GetSpriteObject()->GetSortKey();
                sum += IDX(grunt->m_facing.m_direction);
                sum += grunt->GetStamina();
                sum += grunt->GetToyTimePercent();
                sum += grunt->TilePx().x;
                sum += grunt->TilePx().y;
                PickupType carried = grunt->GetActivePickupType();
                PickupType effective = grunt->ResolveEquippedToolType(carried);
                sum += IDX(effective);
                sum += IDX(grunt->GetCarriedToyType());
                sum += grunt->GetDaFlag();
                sum += grunt->IsEntranceCommitted();
                sum += grunt->IsBusy();
                i32 priority = WeaponPriority(carried);
                sum += priority;
                sum += grunt->IsInCombat();
                sum += grunt->IsAttackQueued();
                sum += grunt->GetArrivalAction();
                sum += grunt->IsAttackWindupActive();
                sum += grunt->IsNeighborScanEnabled();
                sum += g_frameTime;
                sum += rand();
            }
        }
    }
    return sum;
}
