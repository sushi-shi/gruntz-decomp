#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/CommandMgr.h>

#include <Gruntz/GameLevel.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommand.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/RezSync.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/State.h>
#include <Gruntz/WwdGameReg.h>
#include <Io/FileMem.h>
#include <Utils/PackedReadWrite.h>
#include <Wap32/TileGeometry.h>

#include <string.h>

RVA_DYNINIT(0x000235e0, 0x5, s_gruntDirNorth)
RVA_DYNINIT(0x00023600, 0x1a, s_gruntDirNorth)
RVA_DYNINIT(0x00023630, 0x5, s_gruntDirNorthEast)
RVA_DYNINIT(0x00023650, 0x1a, s_gruntDirNorthEast)
RVA_DYNINIT(0x00023680, 0x5, s_gruntDirEast)
RVA_DYNINIT(0x000236a0, 0x1f, s_gruntDirEast)
RVA_DYNINIT(0x000236d0, 0x5, s_gruntDirSouthEast)
RVA_DYNINIT(0x000236f0, 0x1a, s_gruntDirSouthEast)
RVA_DYNINIT(0x00023720, 0x5, s_gruntDirSouth)
RVA_DYNINIT(0x00023740, 0x1f, s_gruntDirSouth)
RVA_DYNINIT(0x00023770, 0x5, s_gruntDirSouthWest)
RVA_DYNINIT(0x00023790, 0x1f, s_gruntDirSouthWest)
RVA_DYNINIT(0x000237c0, 0x5, s_gruntDirWest)
RVA_DYNINIT(0x000237e0, 0x1f, s_gruntDirWest)
RVA_DYNINIT(0x00023810, 0x5, s_gruntDirNorthWest)
RVA_DYNINIT(0x00023830, 0x17, s_gruntDirNorthWest)
RVA_DYNINIT(0x00023860, 0x5, s_gruntDirCenter)
RVA_DYNINIT(0x00023880, 0x1a, s_gruntDirCenter)

RVA_DYNINIT(0x000238b0, 0xa, s_freeList)
RVA_DYNINIT(0x000238d0, 0xd, s_freeList)
RVA_DYNINIT(0x000238f0, 0xe, s_freeList)
RVA_DYNINIT(0x00023910, 0x1f, s_freeList)
DATA(0x0022b5d0)
CPtrList CGruntzSingleCommand::s_freeList(10);

RVA_DYNINIT(0x00023940, 0xa, s_freeList)
RVA_DYNINIT(0x00023960, 0xd, s_freeList)
RVA_DYNINIT(0x00023980, 0xe, s_freeList)
RVA_DYNINIT(0x000239a0, 0x1f, s_freeList)
DATA(0x0022b640)
CPtrList CGruntzMultiCommand::s_freeList(10);

DATA(0x001e9608)
const u16 g_unitIndexBitTable[16] = {
    0x0001,
    0x0002,
    0x0004,
    0x0008,
    0x0010,
    0x0020,
    0x0040,
    0x0080,
    0x0100,
    0x0200,
    0x0400,
    0x0800,
    0x1000,
    0x2000,
    0x4000,
    0x8000
};

RVA(0x000239d0, 0xf)
b32 CCommandMgr::Init(CGruntzMgr* manager) {
    m_manager = manager;
    return true;
}

RVA(0x000239f0, 0xc)
void CCommandMgr::Term() {
    m_manager = NULL;
    ClearCommands();
}

RVA(0x00023a10, 0xe7)
b32 CCommandMgr::ProcessAllCommands(i32 scheduleSlot) {
    b32 isMultiplayer = (m_manager->GetCurrentState()->GetType() == GAMESTATE_MULTI);
    CPlay* play = static_cast<CPlay*>(m_manager->GetCurrentState());
    CGruntzCommand* commandsByPlayer[PLAYER_SLOT_COUNT];
    commandsByPlayer[0] = NULL;
    commandsByPlayer[1] = NULL;
    commandsByPlayer[2] = NULL;
    commandsByPlayer[3] = NULL;
    i32 i;
    for (i = 0; i < m_queuedCommands.GetCount(); i++) {
        POSITION pos = m_queuedCommands.FindIndex(i);
        CGruntzCommand* command = static_cast<CGruntzCommand*>(m_queuedCommands.GetAt(pos));
        if ((command->m_submitFlags & COMMAND_SUBMIT_IMMEDIATE)
            || ((command->m_submitFlags & COMMAND_SUBMIT_SCHEDULED)
                && command->m_scheduleSlot == scheduleSlot)) {
            if (isMultiplayer) {
                commandsByPlayer[command->m_playerIndex] = command;
            } else {
                command->Process(play);
                command->Free();
            }
            m_queuedCommands.RemoveAt(pos);
            i--;
        }
    }
    if (isMultiplayer) {
        for (i = 0; i < PLAYER_SLOT_COUNT; i++) {
            CGruntzCommand* command = commandsByPlayer[i % PLAYER_SLOT_COUNT];
            if (command) {
                command->Process(play);
                command->Free();
            }
        }
    }
    return true;
}

RVA(0x00023b40, 0x53)
void CCommandMgr::RemoveCommand(u8 playerIndex, u8 scheduleSlot) {
    for (i32 i = 0; i < m_queuedCommands.GetCount(); i++) {
        POSITION pos = m_queuedCommands.FindIndex(i);
        CGruntzCommand* command = static_cast<CGruntzCommand*>(m_queuedCommands.GetAt(pos));
        if (command->m_scheduleSlot == scheduleSlot && command->m_playerIndex == playerIndex) {
            m_queuedCommands.RemoveAt(pos);
            command->Free();
            return;
        }
    }
}

RVA(0x00023bc0, 0x25)
void CCommandMgr::RecycleQueuedCommands() {
    while (m_queuedCommands.GetCount()) {
        CGruntzCommand* command = static_cast<CGruntzCommand*>(m_queuedCommands.RemoveTail());
        if (command) {
            command->Free();
        }
    }
}

RVA(0x00023c00, 0x1c)
void CCommandMgr::ClearCommands() {
    RecycleQueuedCommands();
    m_pendingLocalCommands.RemoveAll();
    CGruntzSingleCommand::FreeAll();
    CGruntzMultiCommand::FreeAll();
}

RVA(0x00023c30, 0x47)
void CCommandMgr::EnqueueSingle(
    b32 isLocalCommand,
    u8 playerIndex,
    u8 unitIndex,
    u8 commandKind,
    u16 targetXOrPlayerIndex,
    u16 targetYOrUnitIndex,
    u8 pickupType,
    u8 scheduleSlot
) {
    CGruntzSingleCommand* command = CGruntzSingleCommand::GetFreeCommand();
    command->Init(
        playerIndex,
        commandKind,
        scheduleSlot,
        targetXOrPlayerIndex,
        targetYOrUnitIndex,
        unitIndex,
        pickupType
    );
    AddCommand(isLocalCommand, command);
}

RVA(0x00023ca0, 0x47)
void CCommandMgr::EnqueueMulti(
    b32 isLocalCommand,
    u8 playerIndex,
    u8 unitCount,
    u8* unitIndices,
    u8 commandKind,
    u16 targetXOrPlayerIndex,
    u16 targetYOrUnitIndex,
    u8 scheduleSlot
) {
    CGruntzMultiCommand* command = CGruntzMultiCommand::GetFreeCommand();
    command->Init(
        playerIndex,
        commandKind,
        scheduleSlot,
        targetXOrPlayerIndex,
        targetYOrUnitIndex,
        unitCount,
        unitIndices
    );
    AddCommand(isLocalCommand, command);
}

RVA(0x00023d10, 0x5a)
void CCommandMgr::AddCommand(b32 isLocalCommand, CGruntzCommand* command) {
    if (!command) {
        return;
    }
    if (isLocalCommand) {
        if (m_manager->GetCurrentState()->GetType() == GAMESTATE_PLAY) {
            command->m_submitFlags = COMMAND_SUBMIT_IMMEDIATE;
        } else if (m_manager->GetCurrentState()->GetType() == GAMESTATE_MULTI) {
            command->m_submitFlags = COMMAND_SUBMIT_PENDING_SLOT;
        }
        m_pendingLocalCommands.AddTail(command);
    }
    m_queuedCommands.AddTail(command);
}

RVA(0x00023d90, 0x64)
void CCommandMgr::EnqueuePlaceGruntAtScreenPoint(
    b32 isLocalCommand,
    u8 playerIndex,
    u16 screenX,
    u16 screenY,
    u8 scheduleSlot
) {
    CGameLevel* level = m_manager->m_world->GetLevel();
    CPoint point = level->ViewportToWorld(CPoint(screenX, screenY));
    point.x = (point.x & ~TILE_MASK_PX) + TILE_HALF_PX;
    point.y = (point.y & ~TILE_MASK_PX) + TILE_HALF_PX;
    EnqueueSingle(
        isLocalCommand,
        playerIndex,
        0,
        IDX(PLAYERCMD_PLACE_GRUNT),
        point.x,
        point.y,
        IDX(PICKUP_NONE),
        scheduleSlot
    );
}

RVA(0x00023e20, 0x2f)
b32 CGruntzCommand::Init(
    u8 playerIndex,
    u8 commandKind,
    u8 scheduleSlot,
    u16 targetXOrPlayerIndex,
    u16 targetYOrUnitIndex
) {
    m_playerIndex = playerIndex;
    m_commandKind = commandKind;
    m_scheduleSlot = scheduleSlot;
    m_targetXOrPlayerIndex = targetXOrPlayerIndex;
    m_targetYOrUnitIndex = targetYOrUnitIndex;
    return true;
}

RVA(0x00023e60, 0x42)
b32 CGruntzSingleCommand::Init(
    u8 playerIndex,
    u8 commandKind,
    u8 scheduleSlot,
    u16 targetXOrPlayerIndex,
    u16 targetYOrUnitIndex,
    u8 unitIndex,
    u8 pickupType
) {
    if (!CGruntzCommand::Init(
            playerIndex,
            commandKind,
            scheduleSlot,
            targetXOrPlayerIndex,
            targetYOrUnitIndex
        )) {
        return false;
    }
    m_unitIndex = unitIndex;
    m_pickupType = pickupType;
    return true;
}

RVA(0x00023ed0, 0x83)
b32 CGruntzMultiCommand::Init(
    u8 playerIndex,
    u8 commandKind,
    u8 scheduleSlot,
    u16 targetXOrPlayerIndex,
    u16 targetYOrUnitIndex,
    u8 unitCount,
    u8* unitIndices
) {
    if (!unitIndices) {
        return false;
    }
    if (unitCount > 16) {
        return false;
    }
    if (!CGruntzCommand::Init(
            playerIndex,
            commandKind,
            scheduleSlot,
            targetXOrPlayerIndex,
            targetYOrUnitIndex
        )) {
        return false;
    }

    m_unitMask = 0;
    for (i32 i = 0; i < unitCount; i++) {
        m_unitMask |= g_unitIndexBitTable[unitIndices[i]];
    }
    return true;
}

RVA(0x00023f90, 0x48)
i32 CGruntzSingleCommand::DecodePacket(char* data, i32) {
    char* start = data;
    ++data;
    m_playerIndex = *data++;
    m_commandKind = static_cast<u8>(*data++);
    m_scheduleSlot = *data++;
    m_targetXOrPlayerIndex = PeekI16(data);
    data += 2;
    m_targetYOrUnitIndex = PeekI16(data);
    data += 2;
    m_unitIndex = *data++;

    if (m_commandKind >= PLAYERCMD_WITH_ITEM_FIRST) {
        m_pickupType = static_cast<PickupType>(*data++);
    }
    return data - start;
}

RVA(0x00024000, 0x3e)
i32 CGruntzMultiCommand::DecodePacket(char* data, i32) {
    char* start = data;
    ++data;
    m_playerIndex = *data++;
    m_commandKind = static_cast<u8>(*data++);
    m_scheduleSlot = *data++;
    m_targetXOrPlayerIndex = PeekI16(data);
    data += 2;
    m_targetYOrUnitIndex = PeekI16(data);
    data += 2;
    m_unitMask = static_cast<u16>(PeekI16(data));
    data += 2;
    return data - start;
}

RVA(0x00024050, 0x57)
i32 CGruntzSingleCommand::EncodePacket(char* buffer, i32) {
    char* start = buffer;
    *buffer = static_cast<char>(GetType());
    *++buffer = m_playerIndex;
    *++buffer = static_cast<char>(IDX(m_commandKind));
    *++buffer = m_scheduleSlot;
    char* w = buffer + 1;
    PokeI16(w, m_targetXOrPlayerIndex);
    w += 2;
    PokeI16(w, m_targetYOrUnitIndex);
    w += 2;
    *w = m_unitIndex;
    w++;
    if (m_commandKind >= PLAYERCMD_WITH_ITEM_FIRST) {
        *w = static_cast<char>(IDX(m_pickupType));
        w++;
    }
    return w - start;
}

RVA(0x000240d0, 0x4d)
i32 CGruntzMultiCommand::EncodePacket(char* buffer, i32) {
    char* start = buffer;
    *buffer = static_cast<char>(GetType());
    *++buffer = m_playerIndex;
    *++buffer = static_cast<char>(IDX(m_commandKind));
    *++buffer = m_scheduleSlot;
    char* w = buffer + 1;
    PokeI16(w, m_targetXOrPlayerIndex);
    w += 2;
    PokeI16(w, m_targetYOrUnitIndex);
    w += 2;
    PokeI16(w, static_cast<i16>(m_unitMask));
    w += 2;
    return w - start;
}

RVA(0x00024140, 0x35)
b32 CGruntzSingleCommand::Process(CPlay* play) {
    if (!play) {
        return false;
    }

    return play->ExecuteCommand(
        m_playerIndex,
        m_unitIndex,
        m_commandKind,
        m_targetXOrPlayerIndex,
        m_targetYOrUnitIndex,
        m_pickupType,
        m_scheduleSlot
    );
}

RVA(0x00024190, 0x6c)
b32 CGruntzMultiCommand::Process(CPlay* play) {
    if (!play) {
        return false;
    }
    b32 ok = true;
    for (i32 i = 0; i < 16; i++) {
        if (g_unitIndexBitTable[i] & m_unitMask) {
            if (!play->ExecuteCommand(
                    m_playerIndex,
                    i,
                    m_commandKind,
                    m_targetXOrPlayerIndex,
                    m_targetYOrUnitIndex,
                    IDX(PICKUP_NONE),
                    m_scheduleSlot
                )) {
                ok = false;
            }
        }
    }
    return ok;
}

RVA(0x00024220, 0x2b)
CGruntzSingleCommand* CGruntzSingleCommand::GetFreeCommand() {
    if (s_freeList.GetCount()) {
        return static_cast<CGruntzSingleCommand*>(s_freeList.RemoveTail());
    }
    return new CGruntzSingleCommand;
}

RVA(0x00024260, 0x6)
b32 CGruntzSingleCommand::Term() {
    return true;
}

RVA(0x00024280, 0x3)
u8 CGruntzSingleCommand::GetType() {
    return IDX(COMMAND_RECORD_SINGLE);
}

RVA(0x000242a0, 0xc)
void CGruntzSingleCommand::Free() {
    s_freeList.AddHead(this);
}

RVA_COMPGEN(0x000242c0, 0x1e, ??_GCGruntzSingleCommand@@UAEPAXI@Z)
RVA_COMPGEN(0x000242f0, 0x7, ??1CGruntzSingleCommand@@UAE@XZ)

RVA(0x00024310, 0x6)
b32 CGruntzCommand::Term() {
    return true;
}

RVA_COMPGEN(0x00024330, 0x20, ??_GCGruntzCommand@@UAEPAXI@Z)

RVA(0x00024360, 0x2b)
CGruntzMultiCommand* CGruntzMultiCommand::GetFreeCommand() {
    if (s_freeList.GetCount()) {
        return static_cast<CGruntzMultiCommand*>(s_freeList.RemoveTail());
    }
    return new CGruntzMultiCommand;
}

RVA(0x000243a0, 0x6)
b32 CGruntzMultiCommand::Term() {
    return true;
}

RVA(0x000243c0, 0x3)
u8 CGruntzMultiCommand::GetType() {
    return IDX(COMMAND_RECORD_MULTI);
}

RVA(0x000243e0, 0xc)
void CGruntzMultiCommand::Free() {
    s_freeList.AddHead(this);
}

RVA_COMPGEN(0x00024400, 0x1e, ??_GCGruntzMultiCommand@@UAEPAXI@Z)
RVA_COMPGEN(0x00024430, 0x7, ??1CGruntzMultiCommand@@UAE@XZ)

RVA(0x00024450, 0x29)
void CGruntzSingleCommand::FreeAll() {
    while (s_freeList.GetCount()) {
        CGruntzCommand* command = static_cast<CGruntzCommand*>(s_freeList.RemoveTail());
        if (command) {
            delete command;
        }
    }
}

RVA(0x00024490, 0x29)
void CGruntzMultiCommand::FreeAll() {
    while (s_freeList.GetCount()) {
        CGruntzCommand* command = static_cast<CGruntzCommand*>(s_freeList.RemoveTail());
        if (command) {
            delete command;
        }
    }
}

RVA(0x000244d0, 0x3b)
b32 CGruntzSingleCommand::Archive(CArchiver* s, i32 mode, u32, long) {
    if (!s) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE:
            if (!Save(s)) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (!Load(s)) {
                return false;
            }
            break;
    }
    return true;
}

RVA(0x00024520, 0x98)
b32 CGruntzSingleCommand::Save(CArchiver* s) {
    if (!s) {
        return false;
    }
    if (!g_gameReg->World()) {
        return false;
    }
    s->Write(&m_playerIndex, sizeof(m_playerIndex));
    s->Write(&m_commandKind, sizeof(m_commandKind));
    s->Write(&m_scheduleSlot, sizeof(m_scheduleSlot));
    s->Write(&m_targetXOrPlayerIndex, sizeof(m_targetXOrPlayerIndex));
    s->Write(&m_targetYOrUnitIndex, sizeof(m_targetYOrUnitIndex));
    s->Write(&m_submitFlags, sizeof(m_submitFlags));
    s->Write(&m_unitIndex, sizeof(m_unitIndex));
    s->Write(&m_pickupType, sizeof(m_pickupType));
    return true;
}

RVA(0x000245f0, 0x98)
b32 CGruntzSingleCommand::Load(CArchiver* s) {
    if (!s) {
        return false;
    }
    if (!g_gameReg->World()) {
        return false;
    }
    s->Read(&m_playerIndex, sizeof(m_playerIndex));
    s->Read(&m_commandKind, sizeof(m_commandKind));
    s->Read(&m_scheduleSlot, sizeof(m_scheduleSlot));
    s->Read(&m_targetXOrPlayerIndex, sizeof(m_targetXOrPlayerIndex));
    s->Read(&m_targetYOrUnitIndex, sizeof(m_targetYOrUnitIndex));
    s->Read(&m_submitFlags, sizeof(m_submitFlags));
    s->Read(&m_unitIndex, sizeof(m_unitIndex));
    s->Read(&m_pickupType, sizeof(m_pickupType));
    return true;
}

RVA(0x000246c0, 0x3b)
b32 CGruntzMultiCommand::Archive(CArchiver* s, i32 mode, u32, long) {
    if (!s) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE:
            if (!Save(s)) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (!Load(s)) {
                return false;
            }
            break;
    }
    return true;
}

RVA(0x00024710, 0x8b)
b32 CGruntzMultiCommand::Save(CArchiver* s) {
    if (!s) {
        return false;
    }
    if (!g_gameReg->World()) {
        return false;
    }
    s->Write(&m_playerIndex, sizeof(m_playerIndex));
    s->Write(&m_commandKind, sizeof(m_commandKind));
    s->Write(&m_scheduleSlot, sizeof(m_scheduleSlot));
    s->Write(&m_targetXOrPlayerIndex, sizeof(m_targetXOrPlayerIndex));
    s->Write(&m_targetYOrUnitIndex, sizeof(m_targetYOrUnitIndex));
    s->Write(&m_submitFlags, sizeof(m_submitFlags));
    s->Write(&m_unitMask, sizeof(m_unitMask));
    return true;
}

RVA(0x000247d0, 0x8b)
b32 CGruntzMultiCommand::Load(CArchiver* s) {
    if (!s) {
        return false;
    }
    if (!g_gameReg->World()) {
        return false;
    }
    s->Read(&m_playerIndex, sizeof(m_playerIndex));
    s->Read(&m_commandKind, sizeof(m_commandKind));
    s->Read(&m_scheduleSlot, sizeof(m_scheduleSlot));
    s->Read(&m_targetXOrPlayerIndex, sizeof(m_targetXOrPlayerIndex));
    s->Read(&m_targetYOrUnitIndex, sizeof(m_targetYOrUnitIndex));
    s->Read(&m_submitFlags, sizeof(m_submitFlags));
    s->Read(&m_unitMask, sizeof(m_unitMask));
    return true;
}

RVA(0x00024890, 0x18d)
b32 CCommandMgr::Archive(CArchiver* stream, i32 mode, u32 typeId, long payload) {
    if (!stream) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE: {
            if (!Save(stream)) {
                return false;
            }
            i32 count = m_queuedCommands.GetCount();
            stream->Write(&count, sizeof(count));

            POSITION pos = m_queuedCommands.GetHeadPosition();
            while (pos != NULL) {
                CGruntzCommand* command =
                    static_cast<CGruntzCommand*>(m_queuedCommands.GetNext(pos));
                i32 type = command->GetType();
                stream->Write(&type, sizeof(type));
                if (!command->Archive(
                        stream,
                        SERIAL_SAVE,
                        static_cast<LogicTypeId>(typeId),
                        payload
                    )) {
                    return false;
                }
            }
            break;
        }
        case SERIAL_LOAD: {
            if (!Load(stream)) {
                return false;
            }
            ClearCommands();
            u32 count;
            stream->Read(&count, sizeof(count));
            for (u32 i = 0; i < count; i++) {
                i32 type;
                stream->Read(&type, sizeof(type));
                CGruntzCommand* command;
                if (type == IDX(COMMAND_RECORD_SINGLE)) {
                    command = CGruntzSingleCommand::GetFreeCommand();
                    if (!command->Archive(
                            stream,
                            SERIAL_LOAD,
                            static_cast<LogicTypeId>(typeId),
                            payload
                        )) {
                        return false;
                    }
                } else if (type == IDX(COMMAND_RECORD_MULTI)) {
                    command = CGruntzMultiCommand::GetFreeCommand();
                    if (!command->Archive(
                            stream,
                            SERIAL_LOAD,
                            static_cast<LogicTypeId>(typeId),
                            payload
                        )) {
                        return false;
                    }
                } else {
                    return false;
                }
                m_queuedCommands.AddTail(command);
            }
            break;
        }
    }
    return true;
}

RVA(0x00024a90, 0x20)
b32 CCommandMgr::Save(CArchiver* stream) {
    if (!stream) {
        return false;
    }
    return g_gameReg->World() != NULL;
}

RVA(0x00024ac0, 0x20)
b32 CCommandMgr::Load(CArchiver* stream) {
    if (stream == NULL) {
        return false;
    }
    return g_gameReg->World() != NULL;
}
