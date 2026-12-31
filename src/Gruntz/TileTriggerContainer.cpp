#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/TileTriggerContainer.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDSurface.h>
#include <Gruntz/FontConfig.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LevelCollisionInline.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/TileActionEvent.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TileTriggerLogicInline.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Io/FileMem.h>
#include <Wap32/CoordUnset.h>
#include <Wwd/WwdGameObjectFamily.h>

#include <new>

RVA_DYNINIT(0x00115c30, 0x5, s_gruntDirNorth)
RVA_DYNINIT(0x00115c50, 0x1a, s_gruntDirNorth)
RVA_DYNINIT(0x00115c80, 0x5, s_gruntDirNorthEast)
RVA_DYNINIT(0x00115ca0, 0x1a, s_gruntDirNorthEast)
RVA_DYNINIT(0x00115cd0, 0x5, s_gruntDirEast)
RVA_DYNINIT(0x00115cf0, 0x1f, s_gruntDirEast)
RVA_DYNINIT(0x00115d20, 0x5, s_gruntDirSouthEast)
RVA_DYNINIT(0x00115d40, 0x1a, s_gruntDirSouthEast)
RVA_DYNINIT(0x00115d70, 0x5, s_gruntDirSouth)
RVA_DYNINIT(0x00115d90, 0x1f, s_gruntDirSouth)
RVA_DYNINIT(0x00115dc0, 0x5, s_gruntDirSouthWest)
RVA_DYNINIT(0x00115de0, 0x1f, s_gruntDirSouthWest)
RVA_DYNINIT(0x00115e10, 0x5, s_gruntDirWest)
RVA_DYNINIT(0x00115e30, 0x1f, s_gruntDirWest)
RVA_DYNINIT(0x00115e60, 0x5, s_gruntDirNorthWest)
RVA_DYNINIT(0x00115e80, 0x17, s_gruntDirNorthWest)
RVA_DYNINIT(0x00115eb0, 0x5, s_gruntDirCenter)
RVA_DYNINIT(0x00115ed0, 0x1a, s_gruntDirCenter)

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00115b60, 0x97)
i32 DrawCenteredPageText(
    CGameWorld* world,
    const CString* text,
    RECT* bounds,
    i32 useMessageFont,
    b32 useFrontPage,
    i32 red,
    i32 green,
    i32 blue
) {
    if (world == NULL) {
        return 0;
    }
    CRenderSurface* renderSurface;
    if (useFrontPage != false) {
        renderSurface = world->GetDisplayBuffers()->GetFrontSurface();
        if (renderSurface == NULL) {
            return 0;
        }
    } else {
        renderSurface = world->GetDisplayBuffers()->GetBackBuffer();
        if (renderSurface == NULL) {
            return 0;
        }
    }
    CDDSurface* surface = renderSurface->GetSurface();
    if (surface == NULL) {
        return 0;
    }

    HDC hdc = NULL;
    surface->GetDirectDrawSurface()->GetDC(&hdc);
    g_gameReg->ChatLog()
        ->DrawCenteredText(text, hdc, bounds, useMessageFont, red, green, blue, 1, 2, 3);
    surface->GetDirectDrawSurface()->ReleaseDC(hdc);
    return 1;
}

RVA(0x00115f00, 0x13)
i32 CTileTriggerContainer::Initialize() {
    if (m_initialized != false) {
        return 0;
    }
    m_initialized = true;
    return 1;
}

RVA(0x00115f30, 0x18)
void CTileTriggerContainer::Shutdown() {
    if (m_initialized != false) {
        RemoveAll();
        m_initialized = false;
    }
}

RVA(0x00115f60, 0x300)
CTileTriggerSwitchLogic* CTileTriggerContainer::AddSwitchLogic(
    TrigLogicId logicType,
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
    i32 damageParam,
    i32 requiredPickupType
) {
    CTileTriggerSwitchLogic* obj = NULL;
    switch (logicType) {
        case TRIGID_SWITCH_1:
        case TRIGID_SWITCH_2:
        case TRIGID_SWITCH_5:
            obj = new CTileTriggerSwitchLogic;
            break;
        case TRIGID_MULTI_SWITCH_3:
            obj = new CTileMultiTriggerSwitchLogic;
            break;
        case TRIGID_EXCLUSIVE_SWITCH_4:
            obj = new CTileExclusiveTriggerSwitchLogic;
            break;
        case TRIGID_SECRET_SWITCH_6:
            obj = new CTileSecretTriggerSwitchLogic;
            break;
        case TRIGID_TIME_SWITCH_7:
            obj = new CTileTimeTriggerSwitchLogic;
            break;
        case TRIGID_CHECKPOINT_SWITCH_8:
            obj = new CCheckpointTriggerSwitchLogic;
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

    if (obj->BuildSmall(
            this,
            logicType,
            tileX,
            tileY,
            cellKey,
            local,
            active,
            damageParam,
            requiredPickupType
        )
        == TRIGID_ANY) {

        delete obj;
        return NULL;
    }
    m_switchLogics.AddTail(obj);
    return obj;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00116320, 0x66)
i32 CTileTriggerContainer::RemoveSwitchLogic(i32 cellKey, TrigLogicId logicType) {
    POSITION pos = m_switchLogics.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CTileTriggerSwitchLogic* logic =
            static_cast<CTileTriggerSwitchLogic*>(m_switchLogics.GetNext(pos));
        if (logic->GetType() == logicType && logic->GetCellKey() == cellKey) {

            delete logic;
            m_switchLogics.RemoveAt(cur);
            return 1;
        }
    }
    return 0;
}

RVA(0x001163b0, 0xb2)
CTileTriggerLogic* CTileTriggerContainer::AddLogicDefaults(
    TileCollisionKind tileType,
    TrigLogicId logicType,
    i32 tileX,
    i32 tileY,
    i32 cellKey,
    i32 tileToken,
    i32 dutyOnSpan,
    i32 leadInSpan,
    i32 dutyOffSpan
) {
    RECT empty = {0, 0, 0, 0};
    return AddLogic(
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
void CTileTriggerContainer::AddLogicFromRecord(
    TileCollisionKind tileType,
    TrigLogicId logicType,
    CGameObject* object
) {
    AddLogic(
        tileType,
        logicType,
        object->m_speedX,
        object->m_speedY,
        object->m_id,
        object->m_extent,
        object->m_area,
        object->m_switchRect,
        object->m_clip,
        object->GetLogicRecord()->GetUserRect1(),
        object->GetLogicRecord()->GetUserRect2(),
        object->GetSmarts(),
        object->GetDamage(),
        object->GetPoints(),
        object->GetHealth()
    );
}

// @early-stop
RVA(0x00116610, 0x350)
CTileTriggerLogic* CTileTriggerContainer::AddLogic(
    TileCollisionKind tileType,
    TrigLogicId logicType,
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
    i32 dutyOnSpan,
    i32 leadInSpan,
    i32 dutyOffSpan
) {
    CTileTriggerLogic* obj = NULL;
    switch (logicType) {
        case TRIGID_TILE_TRIGGER_21:
        case TRIGID_TILE_TRIGGER_24:
            obj = new CTileTriggerLogic;
            break;
        case TRIGID_SECRET_TRIGGER_25:
            obj = new CTileSecretTriggerLogic;
            break;
        case TRIGID_COVERED_POWERUP_26:
            obj = new CCoveredPowerupLogic;
            break;
        case TRIGID_TIME_TRIGGER_23:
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
            logicType,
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

    if (logicType == TRIGID_TIME_TRIGGER_23) {
        m_timedLogics.AddTail(obj);
    } else {
        m_idleLogics.AddTail(obj);
    }
    if (logicType == TRIGID_TILE_TRIGGER_21
        && (tileType == TILEKIND_PYRAMID_LATCH_A || tileType == TILEKIND_PYRAMID_LATCH_B)) {
        m_latchedLeaf = obj;
    }
    return obj;
}

RVA(0x00116a40, 0xf5)
CBrickStack* CTileTriggerContainer::AddBrickStack(
    BrickTileId brickTile,
    i32 tileX,
    i32 tileY,
    i32 cellKey,
    RECT revealedToPlayer
) {
    CBrickStack* event = new CBrickStack;
    if (event == NULL) {
        return NULL;
    }
    if (!event->Build(this, brickTile, tileX, tileY, cellKey, revealedToPlayer)) {
        delete event;
        return NULL;
    }
    m_brickStacks.AddTail(event);
    return event;
}

RVA(0x00116b80, 0x120)
CBrickStack* CTileTriggerContainer::AddPlayerBrickStack(
    BrickTileId brickTile,
    i32 tileX,
    i32 tileY,
    i32 cellKey,
    i32 playerSlot
) {
    CBrickStack* event = new CBrickStack;
    if (event == NULL) {
        return NULL;
    }
    RECT revealedToPlayer = {0, 0, 0, 0};
    switch (static_cast<PlayerSlot>(playerSlot)) {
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
            revealedToPlayer.top = revealedToPlayer.right = revealedToPlayer.bottom = 1;
        case PLAYER_SLOT_0:
            revealedToPlayer.left = 1;
            break;
    }
    if (!event->Build(this, brickTile, tileX, tileY, cellKey, revealedToPlayer)) {
        delete event;
        return NULL;
    }
    m_brickStacks.AddTail(event);
    return event;
}

RVA(0x00116cf0, 0x111)
CGiantRockLogic* CTileTriggerContainer::AddGiantRockLogic(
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
i32 CTileTriggerContainer::RemoveIdleLogic(CTileTriggerLogic* logic) {
    POSITION pos = m_idleLogics.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CTileTriggerLogic* elem = static_cast<CTileTriggerLogic*>(m_idleLogics.GetNext(pos));
        if (elem == logic) {

            delete elem;
            m_idleLogics.RemoveAt(cur);
            return 1;
        }
    }
    return 0;
}

RVA(0x00116ee0, 0x2f)
CTileTriggerSwitchLogic*
CTileTriggerContainer::FindSwitchLogic(i32 cellKey, TrigLogicId logicType) {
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
CTileTriggerLogic* CTileTriggerContainer::FindLogic(i32 cellKey, TrigLogicId logicType) {
    POSITION pos = m_idleLogics.GetHeadPosition();
    while (pos != NULL) {
        CTileTriggerLogic* elem = static_cast<CTileTriggerLogic*>(m_idleLogics.GetNext(pos));
        if (elem->m_cellKey == cellKey) {
            if (logicType == TRIGID_ANY) {
                return elem;
            }
            if (elem->m_typeTag == logicType) {
                return elem;
            }
        }
    }
    pos = m_timedLogics.GetHeadPosition();
    while (pos != NULL) {
        CTileTriggerLogic* elem = static_cast<CTileTriggerLogic*>(m_timedLogics.GetNext(pos));
        if (elem->m_cellKey == cellKey) {
            if (logicType == TRIGID_ANY) {
                return elem;
            }
            if (elem->m_typeTag == logicType) {
                return elem;
            }
        }
    }
    return NULL;
}

RVA(0x00116fa0, 0xc7)
void CTileTriggerContainer::RemoveAll() {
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
        CBrickStack* elem = static_cast<CBrickStack*>(m_brickStacks.GetNext(pos));
        delete elem;
    }
    m_brickStacks.RemoveAll();
    m_latchedLeaf = NULL;
}

RVA(0x001170b0, 0x72)
i32 CTileTriggerContainer::UpdateTimedLogics(i32 unusedFrameDelta) {
    POSITION pos = m_timedLogics.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CTileTriggerLogic* elem = static_cast<CTileTriggerLogic*>(m_timedLogics.GetNext(pos));
        i32 disposition = elem->UpdateTimedSequence(unusedFrameDelta);
        if (disposition == 0) {
            m_timedLogics.RemoveAt(cur);
            delete elem;
        } else if (disposition == -1) {
            m_timedLogics.RemoveAt(cur);
            m_idleLogics.AddTail(elem);
        }
    }
    return 1;
}

RVA(0x00117150, 0x53)
i32 CTileTriggerContainer::ActivateTimedLogic(CTileTriggerLogic* logic) {
    POSITION pos = m_idleLogics.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CTileTriggerLogic* elem = static_cast<CTileTriggerLogic*>(m_idleLogics.GetNext(pos));
        if (elem == logic) {
            m_idleLogics.RemoveAt(cur);
            m_timedLogics.AddTail(elem);
            elem->m_dutyOn = false;
            return 1;
        }
    }
    return 0;
}

RVA(0x001171d0, 0x20)
CBrickStack* CTileTriggerContainer::FindBrickStackByCellKey(i32 cellKey) {
    POSITION pos = m_brickStacks.GetHeadPosition();
    while (pos != NULL) {
        CBrickStack* data = static_cast<CBrickStack*>(m_brickStacks.GetNext(pos));
        if (data->m_cellKey == cellKey) {
            return data;
        }
    }
    return NULL;
}

RVA(0x00117200, 0x53)
i32 CTileTriggerContainer::RemoveBrickStack(CBrickStack* event) {
    POSITION pos = m_brickStacks.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur_node = pos;
        CBrickStack* elem = static_cast<CBrickStack*>(m_brickStacks.GetNext(pos));
        if (elem == event) {
            delete elem;
            m_brickStacks.RemoveAt(cur_node);
            return 1;
        }
    }
    return 0;
}

RVA(0x00117280, 0x2ec)
i32 CTileTriggerContainer::Serialize(
    CFileMemBase* archive,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload
) {
    if (archive == NULL) {
        return 0;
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
                if (SerializeSwitchLogic(archive, SERIAL_SAVE, typeId, payload, logic) == 0) {
                    return 0;
                }
            }
            count = m_idleLogics.GetCount();
            archive->Write(&count, sizeof(count));
            pos = m_idleLogics.GetHeadPosition();
            while (pos != NULL) {
                CTileTriggerLogic* logic =
                    static_cast<CTileTriggerLogic*>(m_idleLogics.GetNext(pos));
                if (SerializeTriggerLogic(archive, SERIAL_SAVE, typeId, payload, logic) == 0) {
                    return 0;
                }
            }
            count = m_timedLogics.GetCount();
            archive->Write(&count, sizeof(count));
            pos = m_timedLogics.GetHeadPosition();
            while (pos != NULL) {
                CTileTriggerLogic* logic =
                    static_cast<CTileTriggerLogic*>(m_timedLogics.GetNext(pos));
                if (SerializeTriggerLogic(archive, SERIAL_SAVE, typeId, payload, logic) == 0) {
                    return 0;
                }
            }
            count = m_brickStacks.GetCount();
            archive->Write(&count, sizeof(count));
            pos = m_brickStacks.GetHeadPosition();
            while (pos != NULL) {
                CBrickStack* event = static_cast<CBrickStack*>(m_brickStacks.GetNext(pos));
                if (event->Serialize(archive, SERIAL_SAVE, typeId, payload) == 0) {
                    return 0;
                }
            }
            if (SaveInitialized(archive) == 0) {
                return 0;
            }
            break;
        }
        case SERIAL_LOAD: {
            RemoveAll();
            u32 n;
            u32 i;
            archive->Read(&n, sizeof(n));
            for (i = 0; i < n; i++) {
                CTileTriggerSwitchLogic* logic = static_cast<CTileTriggerSwitchLogic*>(
                    DeserializeLogic(archive, SERIAL_LOAD, typeId, payload)
                );
                if (logic == NULL) {
                    return 0;
                }
                m_switchLogics.AddTail(static_cast<void*>(logic));
            }
            archive->Read(&n, sizeof(n));
            for (i = 0; i < n; i++) {
                CTileTriggerLogic* logic = static_cast<CTileTriggerLogic*>(
                    DeserializeLogic(archive, SERIAL_LOAD, typeId, payload)
                );
                if (logic == NULL) {
                    return 0;
                }
                m_idleLogics.AddTail(static_cast<void*>(logic));
            }
            archive->Read(&n, sizeof(n));
            for (i = 0; i < n; i++) {
                CTileTriggerLogic* logic = static_cast<CTileTriggerLogic*>(
                    DeserializeLogic(archive, SERIAL_LOAD, typeId, payload)
                );
                if (logic == NULL) {
                    return 0;
                }
                m_timedLogics.AddTail(static_cast<void*>(logic));
            }
            archive->Read(&n, sizeof(n));
            for (i = 0; i < n; i++) {
                CBrickStack* event = new CBrickStack;
                if (event->Serialize(archive, SERIAL_LOAD, typeId, payload) == 0) {
                    return 0;
                }
                event->m_owner = this;
                m_brickStacks.AddTail(event);
            }
            if (LoadInitialized(archive) == 0) {
                return 0;
            }
            break;
        }
    }

    return 1;
}

RVA(0x00117630, 0xa4)
i32 CTileTriggerContainer::SerializeSwitchLogic(
    CFileMemBase* archive,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload,
    CTileTriggerSwitchLogic* logic
) {
    if (logic == NULL) {
        return 0;
    }
    TrigLogicId tag = logic->GetType();
    archive->Write(&tag, sizeof(tag));

    switch (tag) {
        case TRIGID_SWITCH_1:

            if (logic->SerializeDispatch(archive, mode, typeId, payload)) {
                break;
            }
            return 0;
        case TRIGID_SWITCH_2:
            if (logic->SerializeDispatch(archive, mode, typeId, payload)) {
                break;
            }
            return 0;
        case TRIGID_MULTI_SWITCH_3:
            if (logic->SerializeDispatch(archive, mode, typeId, payload)) {
                break;
            }
            return 0;
        case TRIGID_EXCLUSIVE_SWITCH_4:
            if (logic->SerializeDispatch(archive, mode, typeId, payload)) {
                break;
            }
            return 0;
        case TRIGID_SWITCH_5:
            if (logic->SerializeDispatch(archive, mode, typeId, payload)) {
                break;
            }
            return 0;
        case TRIGID_SECRET_SWITCH_6:
            if (logic->SerializeDispatch(archive, mode, typeId, payload)) {
                break;
            }
            return 0;
        case TRIGID_TIME_SWITCH_7:
            if (logic->SerializeDispatch(archive, mode, typeId, payload)) {
                break;
            }
            return 0;
        case TRIGID_CHECKPOINT_SWITCH_8:

            if (logic->SerializeDispatch(archive, mode, typeId, payload) == 0) {
                return 0;
            }
            break;
        default:
            return 0;
    }
    return 1;
}

RVA(0x00117710, 0xc0)
i32 CTileTriggerContainer::SerializeTriggerLogic(
    CFileMemBase* archive,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload,
    CTileTriggerLogic* logic
) {
    if (logic == NULL) {
        return 0;
    }
    TrigLogicId tag = logic->m_typeTag;
    archive->Write(&tag, sizeof(tag));

    switch (tag) {
        case TRIGID_GIANT_ROCK_22:
            if ((static_cast<CGiantRockLogic*>(logic))
                    ->SerializeDispatch(archive, mode, typeId, payload)) {
                break;
            }
            return 0;
        case TRIGID_TILE_TRIGGER_21:
            if (logic->SerializeDispatch(archive, mode, typeId, payload)) {
                break;
            }
            return 0;
        case TRIGID_TIME_TRIGGER_23:
            if (logic->SerializeDispatch(archive, mode, typeId, payload)) {
                break;
            }
            return 0;
        case TRIGID_TILE_TRIGGER_24:
            if (logic->SerializeDispatch(archive, mode, typeId, payload)) {
                break;
            }
            return 0;
        case TRIGID_SECRET_TRIGGER_25:
            if (logic->SerializeDispatch(archive, mode, typeId, payload)) {
                break;
            }
            return 0;
        case TRIGID_COVERED_POWERUP_26:
            if (logic->SerializeDispatch(archive, mode, typeId, payload) == 0) {
                return 0;
            }
            break;
        default:
            return 0;
    }
    return 1;
}

#define DESERIALIZE_TRIGGER_LOGIC(base, derived)                                                   \
    {                                                                                              \
        base* obj = new derived;                                                                   \
        if (obj->SerializeDispatch(reader, SERIAL_LOAD, typeId, payload) == 0) {                   \
            return NULL;                                                                           \
        }                                                                                          \
        obj->SetOwner(this);                                                                       \
        obj->SetType(id);                                                                          \
        return obj;                                                                                \
    }

RVA(0x00117800, 0x4d6)
void* CTileTriggerContainer::DeserializeLogic(
    CFileMemBase* reader,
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
        case TRIGID_SWITCH_1:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileTriggerSwitchLogic);
        case TRIGID_SWITCH_2:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileTriggerSwitchLogic);
        case TRIGID_MULTI_SWITCH_3:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileMultiTriggerSwitchLogic);
        case TRIGID_EXCLUSIVE_SWITCH_4:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileExclusiveTriggerSwitchLogic);
        case TRIGID_SWITCH_5:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileTriggerSwitchLogic);
        case TRIGID_SECRET_SWITCH_6:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileSecretTriggerSwitchLogic);
        case TRIGID_TIME_SWITCH_7:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CTileTimeTriggerSwitchLogic);
        case TRIGID_CHECKPOINT_SWITCH_8:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerSwitchLogic, CCheckpointTriggerSwitchLogic);
        case TRIGID_TILE_TRIGGER_21: {
            CTileTriggerLogic* obj = new CTileTriggerLogic;
            if (obj->SerializeDispatch(reader, SERIAL_LOAD, typeId, payload) == 0) {
                return NULL;
            }
            obj->SetOwner(this);
            obj->SetType(id);

            CGameLevel* level = g_gameReg->World()->GetLevel();
            TileCollisionKind tileKind =
                LookupTileOriginCollisionDirect(level, obj->GetTileX(), obj->GetTileY());
            if (tileKind == TILEKIND_PYRAMID_LATCH_A || tileKind == TILEKIND_PYRAMID_LATCH_B) {
                this->m_latchedLeaf = obj;
            }
            return obj;
        }
        case TRIGID_GIANT_ROCK_22:
            DESERIALIZE_TRIGGER_LOGIC(CGiantRockLogic, CGiantRockLogic);
        case TRIGID_TIME_TRIGGER_23:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerLogic, CTileTimeTriggerLogic);
        case TRIGID_TILE_TRIGGER_24:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerLogic, CTileTriggerLogic);
        case TRIGID_SECRET_TRIGGER_25:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerLogic, CTileSecretTriggerLogic);
        case TRIGID_COVERED_POWERUP_26:
            DESERIALIZE_TRIGGER_LOGIC(CTileTriggerLogic, CCoveredPowerupLogic);
        default:
            return NULL;
    }
}

RVA(0x00117e20, 0x36)
i32 CTileTriggerContainer::SaveInitialized(CFileMemBase* archive) {
    if (archive == NULL) {
        return 0;
    }
    if (g_gameReg->World() == NULL) {
        return 0;
    }
    archive->Write(&m_initialized, sizeof(m_initialized));
    return 1;
}

RVA(0x00117e70, 0x36)
i32 CTileTriggerContainer::LoadInitialized(CFileMemBase* archive) {
    if (archive == NULL) {
        return 0;
    }
    if (g_gameReg->World() == NULL) {
        return 0;
    }
    archive->Read(&m_initialized, sizeof(m_initialized));
    return 1;
}

RVA(0x00117ec0, 0x7f)
CGiantRockLogic* CTileTriggerContainer::FindNearbyGiantRock(i32 tileX, i32 tileY) {
    for (i32 scanX = tileX - 1; scanX < tileX + 2; scanX++) {
        for (i32 scanY = tileY - 1; scanY < tileY + 2; scanY++) {

            CGiantRockLogic* logic = static_cast<CGiantRockLogic*>(
                FindLogic(CellKey(scanX, scanY), TRIGID_GIANT_ROCK_22)
            );
            if (logic != NULL) {
                return logic;
            }
        }
    }
    return NULL;
}

// @early-stop
RVA(0x00117f60, 0xa1)
i32 CTileTriggerContainer::RevealTileContents(i32 tileX, i32 tileY, i32 playerSlot) {
    CBrickStack* elem = FindBrickStackAt(tileX, tileY);
    if (elem != NULL) {
        if (playerSlot == IDX(PLAYER_SLOT_ALL)) {
            i32* flags = elem->m_revealedToPlayer;
            for (i32 i = 0; i < 4; i++) {
                flags[i] = 1;
            }
        } else {
            elem->m_revealedToPlayer[playerSlot] = 1;
        }
        elem->SetBrickTile(elem->GetBrickTile());
        return 1;
    }

    if (FindLogic(CellKey(tileX, tileY), TRIGID_COVERED_POWERUP_26) != NULL) {
        return 1;
    }
    CGiantRockLogic* found = FindNearbyGiantRock(tileX, tileY);
    return found != NULL;
}
