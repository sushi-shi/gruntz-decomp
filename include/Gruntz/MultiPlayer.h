#ifndef GRUNTZ_NET_MULTIPLAYER_H
#define GRUNTZ_NET_MULTIPLAYER_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>
#include <NetMgr/NetPacketLayout.h>

// The flag byte of both command messages, beside NET_PACKET_APPLICATION.
GZ_ENUM_CONST_BEGIN(NetCommandFlags)
    NET_COMMAND_DROP = 0x01,
    NET_COMMAND_DROP_LAST = 0x02,
    NET_COMMAND_ADVANCE_2 = 0x10,
    NET_COMMAND_ADVANCE_3 = 0x20
GZ_ENUM_CONST_END(NetCommandFlags)

#pragma pack(push, 1)
struct NetNormalMsg {
    u8 m_flags;
    i32 m_sequence;
    i32 m_windowBase;
    i32 m_checksum;
    u8 m_entryCount;
    u8 m_payload[NET_COMMAND_WIRE_BUFFER_BYTES - 3 * sizeof(i32) - 2 * sizeof(u8)];
};
#pragma pack(pop)

#pragma pack(push, 1)
struct NetDropMsg {
    u8 m_flags;
    u8 m_slot;
    i32 m_sequence;
    i32 m_windowBase;
    i32 m_checksum;
    u8 m_entryCount;
    u8 m_payload[NET_COMMAND_WIRE_BUFFER_BYTES - 3 * sizeof(i32) - 3 * sizeof(u8)];
};
#pragma pack(pop)

#endif // GRUNTZ_NET_MULTIPLAYER_H
