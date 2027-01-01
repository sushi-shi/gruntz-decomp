#ifndef GRUNTZ_COMMANDMGR_H
#define GRUNTZ_COMMANDMGR_H

#include <rva.h>

#include <Gruntz/GruntzCommand.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

class CGruntzMgr;

class CCommandMgr {
public:
    CCommandMgr();

    void RemoveCommand(u8 playerIndex, u8 scheduleSlot);

    b32 Init(CGruntzMgr* manager);

    void Term();

    b32 ProcessAllCommands(i32 scheduleSlot);

    void RecycleQueuedCommands();

    void EnqueueSingle(
        b32 isLocalCommand,
        u8 playerIndex,
        u8 unitIndex,
        u8 commandKind,
        u16 targetXOrPlayerIndex,
        u16 targetYOrUnitIndex,
        u8 pickupType,
        u8 scheduleSlot
    ) {
        AddCommand(
            isLocalCommand,
            playerIndex,
            unitIndex,
            commandKind,
            targetXOrPlayerIndex,
            targetYOrUnitIndex,
            pickupType,
            scheduleSlot
        );
    }

    void EnqueueMulti(
        b32 isLocalCommand,
        u8 playerIndex,
        u8 unitCount,
        u8* unitIndices,
        u8 commandKind,
        u16 targetXOrPlayerIndex,
        u16 targetYOrUnitIndex,
        u8 scheduleSlot
    ) {
        AddCommand(
            isLocalCommand,
            playerIndex,
            unitCount,
            unitIndices,
            commandKind,
            targetXOrPlayerIndex,
            targetYOrUnitIndex,
            scheduleSlot
        );
    }

    void AddCommand(b32 isLocalCommand, CGruntzCommand* command);

    void AddCommand(b32 isLocalCommand, u8 playerIndex, u16 screenX, u16 screenY, u8 scheduleSlot);

    b32 Archive(CArchiver* stream, i32 mode, u32 typeId, long payload);

    b32 Save(CArchiver* stream);

    b32 Load(CArchiver* stream);

    void EnqueuePlaceGruntAtScreenPoint(
        b32 isLocalCommand,
        u8 playerIndex,
        u16 screenX,
        u16 screenY,
        u8 scheduleSlot
    ) {
        AddCommand(isLocalCommand, playerIndex, screenX, screenY, scheduleSlot);
    }

    RVA(0x00085bd0, 0x56)
    ~CCommandMgr() {
        Term();
    }

protected:
    void AddCommand(
        b32 isLocalCommand,
        u8 playerIndex,
        u8 unitIndex,
        u8 commandKind,
        u16 targetXOrPlayerIndex,
        u16 targetYOrUnitIndex,
        u8 pickupType,
        u8 scheduleSlot
    );

    void AddCommand(
        b32 isLocalCommand,
        u8 playerIndex,
        u8 unitCount,
        u8* unitIndices,
        u8 commandKind,
        u16 targetXOrPlayerIndex,
        u16 targetYOrUnitIndex,
        u8 scheduleSlot
    );

private:
    void FreeAll();

public:
    CPtrList m_queuedCommands;
    CPtrList m_pendingLocalCommands;
    CGruntzMgr* m_manager;
};

inline CCommandMgr::CCommandMgr() {
    m_manager = NULL;
    m_pendingLocalCommands.RemoveAll();
}

#endif // GRUNTZ_COMMANDMGR_H
