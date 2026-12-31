#ifndef GRUNTZ_GRUNTZCMDMGR_H
#define GRUNTZ_GRUNTZCMDMGR_H

#include <rva.h>

#include <Gruntz/GruntzCommand.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

class CGruntzMgr;

class CGruntzCmdMgr {
public:
    CGruntzCmdMgr();

    void RemoveScheduledCommand(u8 playerIndex, u8 scheduleSlot);

    b32 SetManager(CGruntzMgr* manager);

    void Shutdown();

    b32 ExecuteScheduledCommands(i32 scheduleSlot);

    void RecycleQueuedCommands();

    void ClearCommands();

    void EnqueueSingle(
        b32 isLocalCommand,
        u8 playerIndex,
        u8 unitIndex,
        u8 commandKind,
        u16 targetXOrPlayerIndex,
        u16 targetYOrUnitIndex,
        u8 pickupType,
        u8 scheduleSlot
    );

    void EnqueueMulti(
        b32 isLocalCommand,
        u8 playerIndex,
        u8 unitCount,
        u8* unitIndices,
        u8 commandKind,
        u16 targetXOrPlayerIndex,
        u16 targetYOrUnitIndex,
        u8 scheduleSlot
    );

    void EnqueueCommand(b32 isLocalCommand, CGruntzCommand* command);

    b32 Serialize(CFileMemBase* stream, SerialMode mode, LogicTypeId typeId, i32 payload);

    b32 CanSaveCommands(CFileMemBase* stream);

    b32 CanLoadCommands(CFileMemBase* stream);

    void EnqueuePlaceGruntAtScreenPoint(
        b32 isLocalCommand,
        u8 playerIndex,
        u16 screenX,
        u16 screenY,
        u8 scheduleSlot
    );

    RVA(0x00085bd0, 0x56)
    ~CGruntzCmdMgr() {
        Shutdown();
    }

    CPtrList m_queuedCommands;
    CPtrList m_pendingLocalCommands;
    CGruntzMgr* m_manager;
};

inline CGruntzCmdMgr::CGruntzCmdMgr() {
    m_manager = NULL;
    m_pendingLocalCommands.RemoveAll();
}

#endif // GRUNTZ_GRUNTZCMDMGR_H
