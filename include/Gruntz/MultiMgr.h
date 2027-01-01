#ifndef GRUNTZ_NET_MULTIMGR_H
#define GRUNTZ_NET_MULTIMGR_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/MultiPlayer.h>
#include <Gruntz/PlayerSlot.h>
#include <Ints.h>

class CGruntzCommand;
class CGruntzMgr;
class CMulti;
class CNetMgr;
class CPlayer;

GZ_ENUM_CONST_BEGIN(NetFrameLayout)
    NET_FRAME_RING = 128,
    NET_FRAME_PAYLOAD_BYTES = 0x400
GZ_ENUM_CONST_END(NetFrameLayout)

// The commands a player gave for one net frame, which lasts as many game frames
// as the command delay.
struct NetFrame {
    i32 m_netFrame;
    u32 m_syncCRC;
    u8 m_commandCount;
    i32 m_payloadLength;
    u8 m_payload[NET_FRAME_PAYLOAD_BYTES];

    static CPtrList s_freeList;
};

NetFrame* AllocateNetFrame(b32 clear);
void RecycleNetFrame(NetFrame* frame);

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

protected:
    b32 ProcessMessage(unsigned long senderId, void* message, unsigned long messageSize);
    b32 ProcessSystemMessage(void* message, unsigned long messageSize);

public:
    i32 SendMessages();
    i32 SendDropMessages();
    b32 SendDropMessage(
        i32 netFrame,
        NetFrame* frame,
        u8 flags,
        i32 droppedPlayerIndex,
        i32 recipientId
    );
    i32 SendNormalMessages();
    b32 SendNormalMessage(CMultiPlayer* player, i32 netFrame);

    CMultiPlayer* AddPlayer(i32 index, i32 state);
    CMultiPlayer* FindPlayerById(i32 playerId);
    void CheckDroppedPlayers();
    CMultiPlayer* GetDeadPlayer(unsigned long timeoutMs);
    b32 IsEveryoneAlive(unsigned long timeoutMs);
    void SetEveryoneLagTime();

    b32 AdvanceFrame();
    b32 IsEveryoneNetFrameReady(i32 netFrame);
    b32 IsEveryoneNetFrameAck(i32 netFrame);
    void SetEveryoneNetFrameReady(i32 netFrame);
    void SetEveryoneNetFrameAck(i32 netFrame);
    void SetFrameCommand(CGruntzCommand* command, u8 frameOffset);
    CGruntzCommand* GetFrameCommand(u8 frame);

    b32 CheckSyncCRC();
    unsigned long CalcSyncCRC();
    void DisplayDebugInfo();

    void SetLocalPlayer(CPlayer* player) {
        m_localPlayer = player;
    }
    i32 GetGameFrame() const {
        return m_gameFrame;
    }

    CGruntzMgr* m_mgr;
    CMulti* m_owner;
    CNetMgr* m_netMgr;
    CPlayer* m_localPlayer;
    i32 m_gameFrame;
    b32 m_netFrameBuilt;
    i32 m_netFrame;
    i32 m_cmdDelay;
    CMultiPlayer m_players[PLAYER_SLOT_COUNT];
    CGruntzCommand* m_frameCommands[NET_FRAME_RING];
    NetFrame m_netFrames[NET_FRAME_RING];
};

#endif // GRUNTZ_NET_MULTIMGR_H
