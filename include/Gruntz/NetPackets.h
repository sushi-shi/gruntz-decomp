#ifndef GRUNTZ_NET_NETPACKETS_H
#define GRUNTZ_NET_NETPACKETS_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/BattlezDifficulty.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/NetMsgId.h>
#include <Gruntz/PlayerSlot.h>
#include <Ints.h>

#include <dplay.h>

GZ_ENUM_CONST_BEGIN(NetPacketLayout)
    NET_PLAYER_NAME_BYTES = 20,
    NET_LEVEL_NAME_BYTES = 128,
    NET_COMMAND_WIRE_BUFFER_BYTES = 0x400,
    NET_RECEIVE_BUFFER_BYTES = 0x800
GZ_ENUM_CONST_END(NetPacketLayout)

struct CNetMsg {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    i32 m_value;
    // @identity-TODO: sent with every message of this size; nothing writes or
    // reads it.
    i32 m_reserved;
};

struct CNetOptionsStatePacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    i32 m_value;
    // @identity-TODO: each options packet global owns a whole wire buffer; the
    // senders transmit the header only and nothing reads this part.
    char m_payload[NET_COMMAND_WIRE_BUFFER_BYTES - 3 * sizeof(i32)];
};

struct CNetChatPacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    i32 m_value;
    char m_text[NET_COMMAND_WIRE_BUFFER_BYTES - 3 * sizeof(i32)];
};

struct CNetVersionPacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    i32 m_butePos;
    i32 m_cfgWord;
    // @identity-TODO: sent zero by SendVersionInfo and ignored by HandleVersionCheck;
    // the transmitted packet size and following version fields require this storage.
    char m_pad10[8];
    i32 m_remoteVersion;
    i32 m_localVersion;
};

struct CNetGameSettingsPacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    b32 m_usesCustomLevel;
    char m_builtInLevelName[NET_LEVEL_NAME_BYTES];
    char m_customLevelName[NET_LEVEL_NAME_BYTES];
    i32 m_cmdDelay;
    i32 m_resendDelay;
    b32 m_dynCmdDelay;
    i32 m_rngSeed;
};

struct CNetPlayerRegistrationPacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    u8 m_active;
    GZ_ENUM_STORAGE(ColorTint, u8) m_color;
    u8 m_humanControlled;
    GZ_ENUM_STORAGE(BattlezDifficulty, u8) m_difficulty;
    u8 m_preferredPlayerIndex;
    u8 m_maxGruntz;
    u8 m_ready;
    i32 m_networkPlayerId;
    char m_name[NET_PLAYER_NAME_BYTES];
};

struct CNetPlayerUpdatePacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    i32 m_playerIndex;
    u8 m_active;
    GZ_ENUM_STORAGE(ColorTint, u8) m_color;
    u8 m_humanControlled;
    GZ_ENUM_STORAGE(BattlezDifficulty, u8) m_difficulty;
    // @identity-TODO: broadcast zero and skipped by ApplyPlayerUpdate. The
    // registration packet uses the corresponding byte for its preferred slot.
    u8 m_pad10;
    u8 m_maxGruntz;
    u8 m_ready;
    i32 m_networkPlayerId;
    char m_name[NET_PLAYER_NAME_BYTES];
};

struct CNetPlayerRecord {
    u8 m_active;
    GZ_ENUM_STORAGE(ColorTint, u8) m_color;
    u8 m_humanControlled;
    GZ_ENUM_STORAGE(BattlezDifficulty, u8) m_difficulty;
    // @identity-TODO: retained in the player-table wire record, between difficulty
    // and maximum grunt count; the table sender and receiver assign it no meaning.
    u8 m_pad04;
    u8 m_maxGruntz;
    u8 m_ready;
    i32 m_networkPlayerId;
    char m_name[NET_PLAYER_NAME_BYTES];
};

struct CNetPlayerTablePacket {
    GZ_ENUM_STORAGE(NetPacketFlags, u8) m_flags;
    NetMsgId m_messageId;
    CNetPlayerRecord m_rows[PLAYER_SLOT_COUNT];
};

#pragma pack(push, 1)
struct NetNormalMsg {
    u8 m_flags;
    i32 m_sequence;
    i32 m_windowBase;
    i32 m_checksum;
    u8 m_entryCount;
    u8 m_payload[NET_COMMAND_WIRE_BUFFER_BYTES - 3 * sizeof(i32) - 2 * sizeof(u8)];
};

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

struct CNetPacketPrefix {
    u8 m_routeFlags;
    u8 m_routeSlot;
};

union CNetWireMsg {
    u8* m_bytes;
    CNetMsg* m_msg;
    CNetPacketPrefix* m_prefix;
    LPDPMSG_GENERIC m_system;
    LPDPMSG_CREATEPLAYERORGROUP m_playerCreated;
    LPDPMSG_DESTROYPLAYERORGROUP m_playerDestroyed;
    CNetPlayerRegistrationPacket* m_playerRegistration;
    CNetPlayerUpdatePacket* m_playerUpdate;
    CNetPlayerTablePacket* m_playerTable;
    CNetVersionPacket* m_versionCheck;
    CNetGameSettingsPacket* m_gameSettings;
    CNetChatPacket* m_chat;
};

#endif // GRUNTZ_NET_NETPACKETS_H
