#ifndef SRC_GRUNTZ_GRUNTZCOMMAND_H
#define SRC_GRUNTZ_GRUNTZCOMMAND_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/PlayerCommandKind.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

GZ_ENUM_BEGIN(GruntzCommandRecordKind)
    COMMAND_RECORD_INVALID = 0,
    COMMAND_RECORD_SINGLE = 1,
    COMMAND_RECORD_MULTI = 2
GZ_ENUM_END(GruntzCommandRecordKind)

GZ_ENUM_FLAGS_BEGIN(GruntzCommandSubmitFlags, i32)
    COMMAND_SUBMIT_SCHEDULED = 0x1,
    COMMAND_SUBMIT_IMMEDIATE = 0x2,
    COMMAND_SUBMIT_PENDING_SLOT = 0x4
GZ_ENUM_FLAGS_END(GruntzCommandSubmitFlags, i32)
GZ_ENUM_FLAGS_OPS(GruntzCommandSubmitFlags)

class CPlay;

class CFileMemBase;

class CGruntzCommand {
public:
    u8 m_playerIndex;
    GZ_ENUM_STORAGE(PlayerCommandKind, u8) m_commandKind;
    u8 m_scheduleSlot;

    i16 m_targetXOrPlayerIndex;
    i16 m_targetYOrUnitIndex;

    GruntzCommandSubmitFlags m_submitFlags;

    virtual ~CGruntzCommand() {}

    virtual b32 Serialize(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload) = 0;

    virtual b32 Save(CFileMemBase* s) = 0;
    virtual b32 Load(CFileMemBase* s) = 0;

    virtual b32 Init(
        u8 playerIndex,
        u8 commandKind,
        u8 scheduleSlot,
        u16 targetXOrPlayerIndex,
        u16 targetYOrUnitIndex
    );
    virtual b32 Term();

    virtual u8 GetType() = 0;

    virtual i32 DecodePacket(char* data, i32 length) = 0;

    virtual i32 EncodePacket(char* buffer, i32 capacity) = 0;

    virtual b32 Process(CPlay* play) = 0;

    virtual void Free() = 0;
};

class CGruntzSingleCommand : public CGruntzCommand {
public:
    u8 m_unitIndex;
    GZ_ENUM_STORAGE(PickupType, i8) m_pickupType;

    b32 Init(
        u8 playerIndex,
        u8 commandKind,
        u8 scheduleSlot,
        u16 targetXOrPlayerIndex,
        u16 targetYOrUnitIndex,
        u8 unitIndex,
        u8 pickupType
    );

    virtual b32 Serialize(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload)
        OVERRIDE;
    virtual b32 Save(CFileMemBase* s) OVERRIDE;
    virtual b32 Load(CFileMemBase* s) OVERRIDE;
    virtual b32 Term() OVERRIDE;
    virtual u8 GetType() OVERRIDE;
    virtual i32 DecodePacket(char* data, i32 length) OVERRIDE;

    virtual i32 EncodePacket(char* buffer, i32 capacity) OVERRIDE;
    virtual b32 Process(CPlay* play) OVERRIDE;
    virtual void Free() OVERRIDE;
    static CGruntzSingleCommand* Allocate();
    static void FreeAll();

    static CPtrList s_freeList;
};

class CGruntzMultiCommand : public CGruntzCommand {
public:
    u16 m_unitMask;

    b32 Init(
        u8 playerIndex,
        u8 commandKind,
        u8 scheduleSlot,
        u16 targetXOrPlayerIndex,
        u16 targetYOrUnitIndex,
        u8 unitCount,
        u8* unitIndices
    );

    virtual b32 Serialize(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload)
        OVERRIDE;
    virtual b32 Save(CFileMemBase* s) OVERRIDE;
    virtual b32 Load(CFileMemBase* s) OVERRIDE;
    virtual b32 Term() OVERRIDE;
    virtual u8 GetType() OVERRIDE;
    virtual i32 DecodePacket(char* data, i32 length) OVERRIDE;

    virtual i32 EncodePacket(char* buffer, i32 capacity) OVERRIDE;
    virtual b32 Process(CPlay* play) OVERRIDE;
    virtual void Free() OVERRIDE;
    static CGruntzMultiCommand* Allocate();
    static void FreeAll();

    static CPtrList s_freeList;
};

#endif // SRC_GRUNTZ_GRUNTZCOMMAND_H
