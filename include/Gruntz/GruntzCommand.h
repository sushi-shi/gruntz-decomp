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

GZ_ENUM_CONST_BEGIN(MultiCommandLimits)
    MULTI_COMMAND_UNIT_MAX = 16
GZ_ENUM_CONST_END(MultiCommandLimits)

class CPlay;

class CArchiver;

class CGruntzCommand {
public:
    u8 m_playerIndex;
    GZ_ENUM_STORAGE(PlayerCommandKind, u8) m_commandKind;
    u8 m_scheduleSlot;

    u16 m_targetXOrPlayerIndex;
    u16 m_targetYOrUnitIndex;

    GruntzCommandSubmitFlags m_submitFlags;

    GruntzCommandSubmitFlags GetSubmitFlags() const {
        return m_submitFlags;
    }
    void SetSubmitFlags(GruntzCommandSubmitFlags submitFlags) {
        m_submitFlags = submitFlags;
    }
    u8 GetScheduleSlot() const {
        return m_scheduleSlot;
    }
    void SetScheduleSlot(u8 scheduleSlot) {
        m_scheduleSlot = scheduleSlot;
    }
    u8 GetPlayerIndex() const {
        return m_playerIndex;
    }

    virtual ~CGruntzCommand() {}

    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) = 0;

    virtual b32 Save(CArchiver* s) = 0;
    virtual b32 Load(CArchiver* s) = 0;

    virtual b32 Init(
        u8 playerIndex,
        u8 commandKind,
        u8 scheduleSlot,
        u16 targetXOrPlayerIndex,
        u16 targetYOrUnitIndex
    );
    RVA(0x00024310, 0x6)
    virtual b32 Term() {
        return true;
    }

    virtual u8 GetType() = 0;

    virtual unsigned long In(u8* data, unsigned long length) = 0;

    virtual unsigned long Out(u8* data, unsigned long capacity) = 0;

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

    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) OVERRIDE;
    virtual b32 Save(CArchiver* s) OVERRIDE;
    virtual b32 Load(CArchiver* s) OVERRIDE;
    RVA(0x00024260, 0x6)
    virtual b32 Term() OVERRIDE {
        return true;
    }
    RVA(0x00024280, 0x3)
    virtual u8 GetType() OVERRIDE {
        return IDX(COMMAND_RECORD_SINGLE);
    }
    virtual unsigned long In(u8* data, unsigned long length) OVERRIDE;
    virtual unsigned long Out(u8* data, unsigned long capacity) OVERRIDE;
    virtual b32 Process(CPlay* play) OVERRIDE;
    RVA(0x000242a0, 0xc)
    virtual void Free() OVERRIDE {
        s_freeList.AddHead(this);
    }
    static CGruntzSingleCommand* GetFreeCommand();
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

    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) OVERRIDE;
    virtual b32 Save(CArchiver* s) OVERRIDE;
    virtual b32 Load(CArchiver* s) OVERRIDE;
    RVA(0x000243a0, 0x6)
    virtual b32 Term() OVERRIDE {
        return true;
    }
    RVA(0x000243c0, 0x3)
    virtual u8 GetType() OVERRIDE {
        return IDX(COMMAND_RECORD_MULTI);
    }
    virtual unsigned long In(u8* data, unsigned long length) OVERRIDE;
    virtual unsigned long Out(u8* data, unsigned long capacity) OVERRIDE;
    virtual b32 Process(CPlay* play) OVERRIDE;
    RVA(0x000243e0, 0xc)
    virtual void Free() OVERRIDE {
        s_freeList.AddHead(this);
    }
    static CGruntzMultiCommand* GetFreeCommand();
    static void FreeAll();

    static CPtrList s_freeList;
};

#endif // SRC_GRUNTZ_GRUNTZCOMMAND_H
