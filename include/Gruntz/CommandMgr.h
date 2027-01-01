#ifndef GRUNTZ_COMMANDMGR_H
#define GRUNTZ_COMMANDMGR_H

#include <rva.h>

#include <Gruntz/GruntzCommand.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/PlayerCommandKind.h>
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

    void PlaceGrunt(u8 playerIndex, u16 x, u16 y) {
        AddCommand(true, playerIndex, 0, IDX(PLAYERCMD_PLACE_GRUNT), x, y, IDX(PICKUP_NONE), 0);
    }
    void GiveTool(u8 playerIndex, u8 unitIndex, u8 tool) {
        AddCommand(true, playerIndex, unitIndex, IDX(PLAYERCMD_GIVE_TOOL), 0, 0, tool, 0);
    }
    void Move(b32 isLocalCommand, u8 playerIndex, u8 unitIndex, u16 x, u16 y) {
        AddCommand(
            isLocalCommand,
            playerIndex,
            unitIndex,
            IDX(PLAYERCMD_MOVE),
            x,
            y,
            IDX(PICKUP_NONE),
            0
        );
    }
    void Move(b32 isLocalCommand, u8 playerIndex, u8 unitCount, u8* unitIndices, u16 x, u16 y) {
        AddCommand(
            isLocalCommand,
            playerIndex,
            unitCount,
            unitIndices,
            IDX(PLAYERCMD_MOVE),
            x,
            y,
            0
        );
    }
    void UseToolAtPoint(b32 isLocalCommand, u8 playerIndex, u8 unitIndex, u16 x, u16 y) {
        AddCommand(
            isLocalCommand,
            playerIndex,
            unitIndex,
            IDX(PLAYERCMD_USE_TOOL_AT_POINT),
            x,
            y,
            IDX(PICKUP_NONE),
            0
        );
    }
    void UseToolAtPoint(
        b32 isLocalCommand,
        u8 playerIndex,
        u8 unitCount,
        u8* unitIndices,
        u16 x,
        u16 y
    ) {
        AddCommand(
            isLocalCommand,
            playerIndex,
            unitCount,
            unitIndices,
            IDX(PLAYERCMD_USE_TOOL_AT_POINT),
            x,
            y,
            0
        );
    }
    void UseToolOnGrunt(
        b32 isLocalCommand,
        u8 playerIndex,
        u8 unitIndex,
        u16 targetPlayerIndex,
        u16 targetUnitIndex
    ) {
        AddCommand(
            isLocalCommand,
            playerIndex,
            unitIndex,
            IDX(PLAYERCMD_USE_TOOL_ON_GRUNT),
            targetPlayerIndex,
            targetUnitIndex,
            IDX(PICKUP_NONE),
            0
        );
    }
    void UseToolOnGrunt(
        b32 isLocalCommand,
        u8 playerIndex,
        u8 unitCount,
        u8* unitIndices,
        u16 targetPlayerIndex,
        u16 targetUnitIndex
    ) {
        AddCommand(
            isLocalCommand,
            playerIndex,
            unitCount,
            unitIndices,
            IDX(PLAYERCMD_USE_TOOL_ON_GRUNT),
            targetPlayerIndex,
            targetUnitIndex,
            0
        );
    }
    void UseToyAtPoint(u8 playerIndex, u8 unitIndex, u16 x, u16 y) {
        AddCommand(
            true,
            playerIndex,
            unitIndex,
            IDX(PLAYERCMD_USE_TOY_AT_POINT),
            x,
            y,
            IDX(PICKUP_NONE),
            0
        );
    }
    void UseToyOnGrunt(u8 playerIndex, u8 unitIndex, u16 targetPlayerIndex, u16 targetUnitIndex) {
        AddCommand(
            true,
            playerIndex,
            unitIndex,
            IDX(PLAYERCMD_USE_TOY_ON_GRUNT),
            targetPlayerIndex,
            targetUnitIndex,
            IDX(PICKUP_NONE),
            0
        );
    }
    void Stop(u8 playerIndex, u8 unitIndex) {
        AddCommand(true, playerIndex, unitIndex, IDX(PLAYERCMD_STOP), 0, 0, IDX(PICKUP_NONE), 0);
    }
    void Stop(u8 playerIndex, u8 unitCount, u8* unitIndices) {
        AddCommand(true, playerIndex, unitCount, unitIndices, IDX(PLAYERCMD_STOP), 0, 0, 0);
    }
    void BeginGuard(u8 playerIndex, u8 unitIndex) {
        AddCommand(
            true,
            playerIndex,
            unitIndex,
            IDX(PLAYERCMD_GUARD_BEGIN),
            0,
            0,
            IDX(PICKUP_NONE),
            0
        );
    }
    void EndGuard(u8 playerIndex, u8 unitIndex) {
        AddCommand(
            true,
            playerIndex,
            unitIndex,
            IDX(PLAYERCMD_GUARD_END),
            0,
            0,
            IDX(PICKUP_NONE),
            0
        );
    }

    void AddCommand(b32 isLocalCommand, CGruntzCommand* command);

    void AddCommand(b32 isLocalCommand, u8 playerIndex, u16 screenX, u16 screenY, u8 scheduleSlot);

    b32 Archive(CArchiver* stream, i32 mode, u32 typeId, long payload);

    b32 Save(CArchiver* stream);

    b32 Load(CArchiver* stream);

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
