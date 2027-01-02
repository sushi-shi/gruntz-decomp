#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/TriggerMgr.h>

#include <DDrawMgr/DDSurface.h>
#include <Gruntz/BrickzLogic.h>
#include <Gruntz/ChatMgr.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Wap/Dynamic.h>
#include <Wap/Wap.h>
#include <Wap32/CoordUnset.h>
#include <Wwd/Archiver.h>
#include <Wwd/PageMgr.h>
#include <Wwd/VirtPage.h>
#include <Wwd/WorldMgr.h>

#include <new>

RVA_DYNINIT(0x00115c30, 0x5, N)
RVA_DYNINIT(0x00115c50, 0x1a, N)
RVA_DYNINIT(0x00115c80, 0x5, NE)
RVA_DYNINIT(0x00115ca0, 0x1a, NE)
RVA_DYNINIT(0x00115cd0, 0x5, E)
RVA_DYNINIT(0x00115cf0, 0x1f, E)
RVA_DYNINIT(0x00115d20, 0x5, SE)
RVA_DYNINIT(0x00115d40, 0x1a, SE)
RVA_DYNINIT(0x00115d70, 0x5, S)
RVA_DYNINIT(0x00115d90, 0x1f, S)
RVA_DYNINIT(0x00115dc0, 0x5, SW)
RVA_DYNINIT(0x00115de0, 0x1f, SW)
RVA_DYNINIT(0x00115e10, 0x5, W)
RVA_DYNINIT(0x00115e30, 0x1f, W)
RVA_DYNINIT(0x00115e60, 0x5, NW)
RVA_DYNINIT(0x00115e80, 0x17, NW)
RVA_DYNINIT(0x00115eb0, 0x5, None)
RVA_DYNINIT(0x00115ed0, 0x1a, None)

RVA(0x00115f00, 0x13)
b32 CTriggerMgr::Init() {
    if (m_initialized != false) {
        return false;
    }
    m_initialized = true;
    return true;
}

RVA(0x00115f30, 0x18)
void CTriggerMgr::Term() {
    if (m_initialized != false) {
        RemoveAll();
        m_initialized = false;
    }
}

RVA(0x00115f60, 0x300)
CTileTriggerSwitchLogic* CTriggerMgr::AddTriggerSwitch(
    i32 logicType,
    i32 tileX,
    i32 tileY,
    i32 cellKey,

    RECT extent,
    RECT area,
    RECT switchRect,
    RECT clip,
    RECT switchRectA,
    RECT switchRectB,
    b32 active,
    unsigned long damageParam,
    i32 requiredPickupType
) {
    CTileTriggerSwitchLogic* obj = NULL;
    switch (logicType) {
        case TRIGID_TOGGLE_SWITCH:
        case TRIGID_HOLD_SWITCH:
        case TRIGID_ONCE_ONLY_SWITCH:
            obj = new CTileTriggerSwitchLogic;
            break;
        case TRIGID_MULTI_SWITCH:
            obj = new CTileMultiTriggerSwitchLogic;
            break;
        case TRIGID_EXCLUSIVE_SWITCH:
            obj = new CTileExclusiveTriggerSwitchLogic;
            break;
        case TRIGID_SECRET_SWITCH:
            obj = new CTileSecretTriggerSwitchLogic;
            break;
        case TRIGID_TIME_SWITCH:
            obj = new CTileTimeTriggerSwitchLogic;
            break;
        case TRIGID_CHECKPOINT_SWITCH:
            obj = new CCheckpointTriggerSwitchLogic;
            break;
    }
    if (obj == NULL) {
        return NULL;
    }

    i32 linkedSwitchKeys[TILE_TRIGGER_SWITCH_MAX];
    memcpy(&linkedSwitchKeys[0], &extent, sizeof(extent));
    memcpy(&linkedSwitchKeys[4], &area, sizeof(area));
    memcpy(&linkedSwitchKeys[8], &switchRect, sizeof(switchRect));
    memcpy(&linkedSwitchKeys[12], &clip, sizeof(clip));
    memcpy(&linkedSwitchKeys[16], &switchRectA, sizeof(switchRectA));
    memcpy(&linkedSwitchKeys[20], &switchRectB, sizeof(switchRectB));

    if (obj->Init(
            this,
            logicType,
            tileX,
            tileY,
            cellKey,
            linkedSwitchKeys,
            active,
            damageParam,
            requiredPickupType
        )
        == false) {

        delete obj;
        return NULL;
    }
    m_switchLogics.AddTail(obj);
    return obj;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00116320, 0x66)
b32 CTriggerMgr::RemoveTriggerSwitch(i32 cellKey, i32 logicType) {
    POSITION pos = m_switchLogics.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CTileTriggerSwitchLogic* logic =
            static_cast<CTileTriggerSwitchLogic*>(m_switchLogics.GetNext(pos));
        if (logic->GetType() == logicType && logic->GetCellKey() == cellKey) {

            delete logic;
            m_switchLogics.RemoveAt(cur);
            return true;
        }
    }
    return false;
}

RVA(0x001163b0, 0xb2)
CTileTriggerLogic* CTriggerMgr::AddTrigger(
    i32 tileType,
    i32 logicType,
    i32 tileX,
    i32 tileY,
    i32 cellKey,
    i32 tileToken,
    unsigned long dutyOnSpan,
    unsigned long leadInSpan,
    unsigned long dutyOffSpan
) {
    RECT empty = {0, 0, 0, 0};
    return AddTrigger(
        tileType,
        logicType,
        tileX,
        tileY,
        cellKey,
        empty,
        empty,
        empty,
        empty,
        empty,
        empty,
        tileToken,
        dutyOnSpan,
        leadInSpan,
        dutyOffSpan
    );
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001164a0, 0x116)
CTileTriggerLogic* CTriggerMgr::AddTrigger(i32 tileType, i32 logicType, CDynamic* object) {
    return AddTrigger(
        tileType,
        logicType,
        object->m_speedX,
        object->m_speedY,
        object->m_id,
        object->m_moveRect,
        object->m_hitRect,
        object->m_attackRect,
        object->m_clip,
        object->GetLogicRecord()->GetUserRect1(),
        object->GetLogicRecord()->GetUserRect2(),
        object->GetSmarts(),
        object->GetDamage(),
        object->GetPoints(),
        object->GetHealth()
    );
}

RVA(0x00116610, 0x350)
CTileTriggerLogic* CTriggerMgr::AddTrigger(
    i32 tileType,
    i32 logicType,
    i32 tileX,
    i32 tileY,
    i32 cellKey,
    RECT extent,
    RECT area,
    RECT switchRect,
    RECT clip,
    RECT switchRectA,
    RECT switchRectB,
    i32 tileToken,
    unsigned long dutyOnSpan,
    unsigned long leadInSpan,
    unsigned long dutyOffSpan
) {
    CTileTriggerLogic* obj = NULL;
    switch (logicType) {
        case TRIGID_TILE_TRIGGER:
        case TRIGID_CRUMBLE_TRIGGER:
            obj = new CTileTriggerLogic;
            break;
        case TRIGID_SECRET_TRIGGER:
            obj = new CTileSecretTriggerLogic;
            break;
        case TRIGID_COVERED_POWERUP:
            obj = new CCoveredPowerupLogic;
            break;
        case TRIGID_TIME_TRIGGER:
            obj = new CTileTimeTriggerLogic;
            break;
    }
    if (obj == NULL) {
        return NULL;
    }

    RECT local[6];
    local[0] = extent;
    local[1] = area;
    local[2] = switchRect;
    local[3] = clip;
    local[4] = switchRectA;
    local[5] = switchRectB;

    if (obj->Build(
            this,
            static_cast<TrigLogicId>(logicType),
            tileX,
            tileY,
            cellKey,
            local,
            tileToken,
            dutyOnSpan,
            leadInSpan,
            dutyOffSpan
        )
        == TRIGID_ANY) {
        delete obj;
        return NULL;
    }

    if (logicType == TRIGID_TIME_TRIGGER) {
        m_timedLogics.AddTail(obj);
    } else {
        m_idleLogics.AddTail(obj);
    }
    if (logicType == TRIGID_TILE_TRIGGER
        && (tileType == TILEKIND_REDPYRAMID_UP || tileType == TILEKIND_REDPYRAMID_DOWN)) {
        m_pyramidLatchTrigger = obj;
    }
    return obj;
}

RVA(0x00116a40, 0xf5)
CBrickzLogic*
CTriggerMgr::AddBrickz(i32 brickTile, i32 tileX, i32 tileY, i32 cellKey, RECT revealedToPlayer) {
    CBrickzLogic* event = new CBrickzLogic;
    if (event == NULL) {
        return NULL;
    }
    if (!event->Build(
            this,
            static_cast<BrickTileId>(brickTile),
            tileX,
            tileY,
            cellKey,
            revealedToPlayer
        )) {
        delete event;
        return NULL;
    }
    m_brickStacks.AddTail(event);
    return event;
}

RVA(0x00116b80, 0x120)
CBrickzLogic*
CTriggerMgr::AddBrickz(i32 brickTile, i32 tileX, i32 tileY, i32 cellKey, i32 playerSlot) {
    CBrickzLogic* event = new CBrickzLogic;
    if (event == NULL) {
        return NULL;
    }
    RECT revealedToPlayer = {0, 0, 0, 0};
    switch (static_cast<PlayerSlot>(playerSlot)) {
        case PLAYER_SLOT_0:
            revealedToPlayer.left = 1;
            break;
        case PLAYER_SLOT_1:
            revealedToPlayer.top = 1;
            break;
        case PLAYER_SLOT_2:
            revealedToPlayer.right = 1;
            break;
        case PLAYER_SLOT_3:
            revealedToPlayer.bottom = 1;
            break;
        case PLAYER_SLOT_ALL:
            revealedToPlayer.left = revealedToPlayer.top = revealedToPlayer.right =
                revealedToPlayer.bottom = 1;
            break;
    }
    if (!event->Build(
            this,
            static_cast<BrickTileId>(brickTile),
            tileX,
            tileY,
            cellKey,
            revealedToPlayer
        )) {
        delete event;
        return NULL;
    }
    m_brickStacks.AddTail(event);
    return event;
}

RVA(0x00116cf0, 0x111)
CGiantRockLogic* CTriggerMgr::AddGiantRockLogic(
    i32 tileX,
    i32 tileY,
    i32 cellKey,
    i32* replacementTiles,
    i32 pickupType,
    i32 textId,
    i32 pickupFaceDirection
) {
    CGiantRockLogic* e = new CGiantRockLogic;
    if (e == NULL) {
        return NULL;
    }
    if (!e->Build(
            this,
            tileX,
            tileY,
            cellKey,
            replacementTiles,
            static_cast<PickupType>(pickupType),
            textId,
            pickupFaceDirection
        )) {
        delete e;
        return NULL;
    }
    m_idleLogics.AddTail(e);
    return e;
}

RVA(0x00116e60, 0x59)
b32 CTriggerMgr::RemoveTrigger(CTileTriggerLogic* logic) {
    POSITION pos = m_idleLogics.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CTileTriggerLogic* elem = static_cast<CTileTriggerLogic*>(m_idleLogics.GetNext(pos));
        if (elem == logic) {

            delete elem;
            m_idleLogics.RemoveAt(cur);
            return true;
        }
    }
    return false;
}

RVA(0x00116ee0, 0x2f)
CTileTriggerSwitchLogic*
CTriggerMgr::GetTriggerSwitchFromID(i32 cellKey, GZ_ENUM_PARAM(TrigLogicId, i32) logicType) {
    POSITION pos = m_switchLogics.GetHeadPosition();
    while (pos != NULL) {
        CTileTriggerSwitchLogic* logic =
            static_cast<CTileTriggerSwitchLogic*>(m_switchLogics.GetNext(pos));
        if (logic->GetCellKey() == cellKey) {
            if (logicType == TRIGID_ANY || logic->GetType() == logicType) {
                return logic;
            }
        }
    }
    return NULL;
}

RVA(0x00116f20, 0x51)
CTileTriggerLogic*
CTriggerMgr::GetTriggerFromID(i32 cellKey, GZ_ENUM_PARAM(TrigLogicId, i32) logicType) {
    POSITION pos = m_idleLogics.GetHeadPosition();
    while (pos != NULL) {
        CTileTriggerLogic* elem = static_cast<CTileTriggerLogic*>(m_idleLogics.GetNext(pos));
        if (elem->GetCellKey() == cellKey) {
            if (logicType == TRIGID_ANY) {
                return elem;
            }
            if (elem->GetLogicType() == logicType) {
                return elem;
            }
        }
    }
    pos = m_timedLogics.GetHeadPosition();
    while (pos != NULL) {
        CTileTriggerLogic* elem = static_cast<CTileTriggerLogic*>(m_timedLogics.GetNext(pos));
        if (elem->GetCellKey() == cellKey) {
            if (logicType == TRIGID_ANY) {
                return elem;
            }
            if (elem->GetLogicType() == logicType) {
                return elem;
            }
        }
    }
    return NULL;
}

RVA(0x00116fa0, 0xc7)
void CTriggerMgr::RemoveAll() {
    POSITION pos = m_idleLogics.GetHeadPosition();
    while (pos != NULL) {
        CTileTriggerLogic* elem = static_cast<CTileTriggerLogic*>(m_idleLogics.GetNext(pos));
        delete elem;
    }
    m_idleLogics.RemoveAll();
    pos = m_switchLogics.GetHeadPosition();
    while (pos != NULL) {
        CTileTriggerSwitchLogic* elem =
            static_cast<CTileTriggerSwitchLogic*>(m_switchLogics.GetNext(pos));
        delete elem;
    }
    m_switchLogics.RemoveAll();
    pos = m_timedLogics.GetHeadPosition();
    while (pos != NULL) {
        CTileTriggerLogic* elem = static_cast<CTileTriggerLogic*>(m_timedLogics.GetNext(pos));
        delete elem;
    }
    m_timedLogics.RemoveAll();
    pos = m_brickStacks.GetHeadPosition();
    while (pos != NULL) {
        CBrickzLogic* elem = static_cast<CBrickzLogic*>(m_brickStacks.GetNext(pos));
        delete elem;
    }
    m_brickStacks.RemoveAll();
    m_pyramidLatchTrigger = NULL;
}

RVA(0x001170b0, 0x72)
b32 CTriggerMgr::Update(unsigned long unusedFrameDelta) {
    POSITION pos = m_timedLogics.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CTileTriggerLogic* elem = static_cast<CTileTriggerLogic*>(m_timedLogics.GetNext(pos));
        i32 disposition = elem->Update(unusedFrameDelta);
        if (disposition == TIMED_SEQUENCE_DONE) {
            m_timedLogics.RemoveAt(cur);
            delete elem;
        } else if (disposition == TIMED_SEQUENCE_IDLE) {
            m_timedLogics.RemoveAt(cur);
            m_idleLogics.AddTail(elem);
        }
    }
    return true;
}

RVA(0x00117150, 0x53)
b32 CTriggerMgr::StartTimedTrigger(CTileTriggerLogic* logic) {
    POSITION pos = m_idleLogics.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CTileTriggerLogic* elem = static_cast<CTileTriggerLogic*>(m_idleLogics.GetNext(pos));
        if (elem == logic) {
            m_idleLogics.RemoveAt(cur);
            m_timedLogics.AddTail(elem);
            elem->m_dutyOn = false;
            return true;
        }
    }
    return false;
}

RVA(0x001171d0, 0x20)
CBrickzLogic* CTriggerMgr::GetBrickzFromID(i32 cellKey) {
    POSITION pos = m_brickStacks.GetHeadPosition();
    while (pos != NULL) {
        CBrickzLogic* data = static_cast<CBrickzLogic*>(m_brickStacks.GetNext(pos));
        if (data->GetCellKey() == cellKey) {
            return data;
        }
    }
    return NULL;
}

RVA(0x00117200, 0x53)
b32 CTriggerMgr::RemoveBrickz(CBrickzLogic* event) {
    POSITION pos = m_brickStacks.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur_node = pos;
        CBrickzLogic* elem = static_cast<CBrickzLogic*>(m_brickStacks.GetNext(pos));
        if (elem == event) {
            delete elem;
            m_brickStacks.RemoveAt(cur_node);
            return true;
        }
    }
    return false;
}

RVA(0x00117280, 0x2ec)
b32 CTriggerMgr::Archive(CArchiver* archive, i32 mode, u32 typeId, long payload) {
    if (archive == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE: {
            POSITION pos;
            i32 count = m_switchLogics.GetCount();
            archive->Write(&count, sizeof(count));
            pos = m_switchLogics.GetHeadPosition();
            while (pos != NULL) {
                CTileTriggerSwitchLogic* logic =
                    static_cast<CTileTriggerSwitchLogic*>(m_switchLogics.GetNext(pos));
                if (SerializeSwitchLogic(
                        archive,
                        SERIAL_SAVE,
                        static_cast<LogicTypeId>(typeId),
                        payload,
                        logic
                    )
                    == false) {
                    return false;
                }
            }
            count = m_idleLogics.GetCount();
            archive->Write(&count, sizeof(count));
            pos = m_idleLogics.GetHeadPosition();
            while (pos != NULL) {
                CTileTriggerLogic* logic =
                    static_cast<CTileTriggerLogic*>(m_idleLogics.GetNext(pos));
                if (SerializeTriggerLogic(
                        archive,
                        SERIAL_SAVE,
                        static_cast<LogicTypeId>(typeId),
                        payload,
                        logic
                    )
                    == false) {
                    return false;
                }
            }
            count = m_timedLogics.GetCount();
            archive->Write(&count, sizeof(count));
            pos = m_timedLogics.GetHeadPosition();
            while (pos != NULL) {
                CTileTriggerLogic* logic =
                    static_cast<CTileTriggerLogic*>(m_timedLogics.GetNext(pos));
                if (SerializeTriggerLogic(
                        archive,
                        SERIAL_SAVE,
                        static_cast<LogicTypeId>(typeId),
                        payload,
                        logic
                    )
                    == false) {
                    return false;
                }
            }
            count = m_brickStacks.GetCount();
            archive->Write(&count, sizeof(count));
            pos = m_brickStacks.GetHeadPosition();
            while (pos != NULL) {
                CBrickzLogic* event = static_cast<CBrickzLogic*>(m_brickStacks.GetNext(pos));
                if (event->Archive(archive, SERIAL_SAVE, typeId, payload) == false) {
                    return false;
                }
            }
            if (Save(archive) == false) {
                return false;
            }
            break;
        }
        case SERIAL_LOAD: {
            RemoveAll();
            u32 n;
            u32 i;
            archive->Read(&n, sizeof(n));
            for (i = 0; i < n; i++) {
                CTileTriggerSwitchLogic* logic =
                    static_cast<CTileTriggerSwitchLogic*>(DeserializeLogic(
                        archive,
                        SERIAL_LOAD,
                        static_cast<LogicTypeId>(typeId),
                        payload
                    ));
                if (logic == NULL) {
                    return false;
                }
                m_switchLogics.AddTail(static_cast<void*>(logic));
            }
            archive->Read(&n, sizeof(n));
            for (i = 0; i < n; i++) {
                CTileTriggerLogic* logic = static_cast<CTileTriggerLogic*>(DeserializeLogic(
                    archive,
                    SERIAL_LOAD,
                    static_cast<LogicTypeId>(typeId),
                    payload
                ));
                if (logic == NULL) {
                    return false;
                }
                m_idleLogics.AddTail(static_cast<void*>(logic));
            }
            archive->Read(&n, sizeof(n));
            for (i = 0; i < n; i++) {
                CTileTriggerLogic* logic = static_cast<CTileTriggerLogic*>(DeserializeLogic(
                    archive,
                    SERIAL_LOAD,
                    static_cast<LogicTypeId>(typeId),
                    payload
                ));
                if (logic == NULL) {
                    return false;
                }
                m_timedLogics.AddTail(static_cast<void*>(logic));
            }
            archive->Read(&n, sizeof(n));
            for (i = 0; i < n; i++) {
                CBrickzLogic* event = new CBrickzLogic;
                if (event->Archive(archive, SERIAL_LOAD, typeId, payload) == false) {
                    return false;
                }
                event->SetOwner(this);
                m_brickStacks.AddTail(event);
            }
            if (Load(archive) == false) {
                return false;
            }
            break;
        }
    }

    return true;
}

RVA(0x00117630, 0xa4)
b32 CTriggerMgr::SerializeSwitchLogic(
    CArchiver* archive,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload,
    CTileTriggerSwitchLogic* logic
) {
    if (logic == NULL) {
        return false;
    }
    TrigLogicId tag = logic->GetType();
    archive->Write(&tag, sizeof(tag));

    switch (tag) {
        case TRIGID_TOGGLE_SWITCH:

            if (logic->Archive(archive, mode, typeId, payload)) {
                break;
            }
            return false;
        case TRIGID_HOLD_SWITCH:
            if (logic->Archive(archive, mode, typeId, payload)) {
                break;
            }
            return false;
        case TRIGID_MULTI_SWITCH:
            if (logic->Archive(archive, mode, typeId, payload)) {
                break;
            }
            return false;
        case TRIGID_EXCLUSIVE_SWITCH:
            if (logic->Archive(archive, mode, typeId, payload)) {
                break;
            }
            return false;
        case TRIGID_ONCE_ONLY_SWITCH:
            if (logic->Archive(archive, mode, typeId, payload)) {
                break;
            }
            return false;
        case TRIGID_SECRET_SWITCH:
            if (logic->Archive(archive, mode, typeId, payload)) {
                break;
            }
            return false;
        case TRIGID_TIME_SWITCH:
            if (logic->Archive(archive, mode, typeId, payload)) {
                break;
            }
            return false;
        case TRIGID_CHECKPOINT_SWITCH:

            if (logic->Archive(archive, mode, typeId, payload) == false) {
                return false;
            }
            break;
        default:
            return false;
    }
    return true;
}

RVA(0x00117710, 0xc0)
b32 CTriggerMgr::SerializeTriggerLogic(
    CArchiver* archive,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload,
    CTileTriggerLogic* logic
) {
    if (logic == NULL) {
        return false;
    }
    TrigLogicId tag = logic->GetLogicType();
    archive->Write(&tag, sizeof(tag));

    switch (tag) {
        case TRIGID_GIANT_ROCK:
            if ((static_cast<CGiantRockLogic*>(logic))->Archive(archive, mode, typeId, payload)) {
                break;
            }
            return false;
        case TRIGID_TILE_TRIGGER:
            if (logic->Archive(archive, mode, typeId, payload)) {
                break;
            }
            return false;
        case TRIGID_TIME_TRIGGER:
            if (logic->Archive(archive, mode, typeId, payload)) {
                break;
            }
            return false;
        case TRIGID_CRUMBLE_TRIGGER:
            if (logic->Archive(archive, mode, typeId, payload)) {
                break;
            }
            return false;
        case TRIGID_SECRET_TRIGGER:
            if (logic->Archive(archive, mode, typeId, payload)) {
                break;
            }
            return false;
        case TRIGID_COVERED_POWERUP:
            if (logic->Archive(archive, mode, typeId, payload) == false) {
                return false;
            }
            break;
        default:
            return false;
    }
    return true;
}

#define DESERIALIZE_TRIGGER_LOGIC(base, derived)                                                   \
    {                                                                                              \
        base* obj = new derived;                                                                   \
        if (obj->Archive(reader, SERIAL_LOAD, typeId, payload) == 0) {                             \
            return NULL;                                                                           \
        }                                                                                          \
        obj->SetOwner(this);                                                                       \
        obj->SetType(id);                                                                          \
        return obj;                                                                                \
    }

RVA(0x00117800, 0x4d6)
void* CTriggerMgr::DeserializeLogic(
    CArchiver* reader,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload
) {
    if (reader == NULL) {
        return NULL;
    }
    if (mode != SERIAL_LOAD) {
        return NULL;
    }
    TrigLogicId id;
    reader->Read(&id, sizeof(id));
    switch (id) {
        case TRIGID_TOGGLE_SWITCH:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileTriggerSwitchLogic);
        case TRIGID_HOLD_SWITCH:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileTriggerSwitchLogic);
        case TRIGID_MULTI_SWITCH:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileMultiTriggerSwitchLogic);
        case TRIGID_EXCLUSIVE_SWITCH:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileExclusiveTriggerSwitchLogic);
        case TRIGID_ONCE_ONLY_SWITCH:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileTriggerSwitchLogic);
        case TRIGID_SECRET_SWITCH:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileSecretTriggerSwitchLogic);
        case TRIGID_TIME_SWITCH:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileTimeTriggerSwitchLogic);
        case TRIGID_CHECKPOINT_SWITCH:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CCheckpointTriggerSwitchLogic);
        case TRIGID_TILE_TRIGGER: {
            CTileTriggerLogic* obj = new CTileTriggerLogic;
            if (obj->Archive(reader, SERIAL_LOAD, typeId, payload) == false) {
                return NULL;
            }
            obj->SetOwner(this);
            obj->SetType(id);

            CWorldMgr* level = g_pGruntzMgr->World()->GetLevel();
            TileCollisionKind tileKind = level->LookupTile(obj->GetTileX(), obj->GetTileY());
            if (tileKind == TILEKIND_REDPYRAMID_UP || tileKind == TILEKIND_REDPYRAMID_DOWN) {
                this->m_pyramidLatchTrigger = obj;
            }
            return obj;
        }
        case TRIGID_GIANT_ROCK:
            DESERIALIZE_TRIGGER_LOGIC(CGiantRockLogic, CGiantRockLogic);
        case TRIGID_TIME_TRIGGER:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerLogic, CTileTimeTriggerLogic);
        case TRIGID_CRUMBLE_TRIGGER:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerLogic, CTileTriggerLogic);
        case TRIGID_SECRET_TRIGGER:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerLogic, CTileSecretTriggerLogic);
        case TRIGID_COVERED_POWERUP:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerLogic, CCoveredPowerupLogic);
        default:
            return NULL;
    }
}

RVA(0x00117e20, 0x36)
b32 CTriggerMgr::Save(CArchiver* archive) {
    if (archive == NULL) {
        return false;
    }
    if (g_pGruntzMgr->World() == NULL) {
        return false;
    }
    archive->Write(&m_initialized, sizeof(m_initialized));
    return true;
}

RVA(0x00117e70, 0x36)
b32 CTriggerMgr::Load(CArchiver* archive) {
    if (archive == NULL) {
        return false;
    }
    if (g_pGruntzMgr->World() == NULL) {
        return false;
    }
    archive->Read(&m_initialized, sizeof(m_initialized));
    return true;
}

RVA(0x00117ec0, 0x7f)
CGiantRockLogic* CTriggerMgr::GetGiantRock(i32 tileX, i32 tileY) {
    for (i32 scanX = tileX - 1; scanX < tileX + 2; scanX++) {
        for (i32 scanY = tileY - 1; scanY < tileY + 2; scanY++) {

            CGiantRockLogic* logic = static_cast<CGiantRockLogic*>(
                GetTriggerFromID(CellKey(scanX, scanY), TRIGID_GIANT_ROCK)
            );
            if (logic != NULL) {
                return logic;
            }
        }
    }
    return NULL;
}

RVA(0x00117f60, 0xa1)
b32 CTriggerMgr::RevealTileContents(i32 tileX, i32 tileY, i32 playerSlot) {
    CBrickzLogic* elem = FindBrickStackAt(tileX, tileY);
    if (elem != NULL) {
        if (playerSlot == IDX(PLAYER_SLOT_ALL)) {
            i32* flags = elem->m_revealedToPlayer;
            for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
                flags[i] = 1;
            }
        } else {
            elem->m_revealedToPlayer[playerSlot] = true;
        }
        elem->SetTile(elem->GetBrickTile());
        return true;
    }

    if (GetTriggerFromID(CellKey(tileX, tileY), TRIGID_COVERED_POWERUP) != NULL) {
        return true;
    }
    CGiantRockLogic* found = GetGiantRock(tileX, tileY);
    return found != NULL;
}
