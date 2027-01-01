#ifndef SRC_GRUNTZ_TRIGGERMGR_H
#define SRC_GRUNTZ_TRIGGERMGR_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/TileActionEvent.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Ints.h>

class CTriggerMgr;
class CTileTriggerLogic;
class CGiantRockLogic;
class CTileTriggerSwitchLogic;
class CDynamic;

class CTriggerMgr {
public:
    CTriggerMgr() {
        m_initialized = false;
    }

    i32 SerializeSwitchLogic(
        CArchiver* archive,
        SerialMode mode,
        LogicTypeId typeId,
        i32 payload,
        CTileTriggerSwitchLogic* logic
    );
    i32 SerializeTriggerLogic(
        CArchiver* archive,
        SerialMode mode,
        LogicTypeId typeId,
        i32 payload,
        CTileTriggerLogic* logic
    );

    POSITION GetIdleHeadPosition() const {
        return m_idleLogics.GetHeadPosition();
    }

    CTileTriggerLogic* GetNextIdleLogic(POSITION& position) {
        return static_cast<CTileTriggerLogic*>(m_idleLogics.GetNext(position));
    }

    POSITION GetTimedHeadPosition() const {
        return m_timedLogics.GetHeadPosition();
    }

    CTileTriggerLogic* GetNextTimedLogic(POSITION& position) {
        return static_cast<CTileTriggerLogic*>(m_timedLogics.GetNext(position));
    }

    i32 RemoveTrigger(CTileTriggerLogic* logic);

    CTileTriggerLogic* FindLogic(i32 cellKey, TrigLogicId logicType);
    i32 Update(unsigned long unusedFrameDelta);
    i32 StartTimedTrigger(CTileTriggerLogic* logic);

    i32 RemoveBrickz(CBrickzLogic* evt);

    RVA(0x000c8640, 0x70)
    ~CTriggerMgr() {
        Term();
    }

    CTileTriggerLogic* AddTrigger(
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
    );

    CTileTriggerLogic* AddTrigger(
        i32 tileType,
        i32 logicType,
        i32 tileX,
        i32 tileY,
        i32 cellKey,
        i32 tileToken,
        unsigned long dutyOnSpan,
        unsigned long leadInSpan,
        unsigned long dutyOffSpan
    );

    void AddLogicFromRecord(TileCollisionKind tileType, TrigLogicId logicType, CDynamic* object);

    CBrickzLogic*
    AddBrickz(i32 brickTile, i32 tileX, i32 tileY, i32 cellKey, RECT revealedToPlayer);

    CGiantRockLogic* AddGiantRockLogic(
        i32 tileX,
        i32 tileY,
        i32 cellKey,
        i32* replacementTiles,
        i32 pickupType,
        i32 textId,
        i32 pickupFaceDirection
    );

    CBrickzLogic* AddBrickz(i32 brickTile, i32 tileX, i32 tileY, i32 cellKey, i32 playerSlot);

    i32 Init();
    i32 RemoveTriggerSwitch(i32 cellKey, i32 logicType);

    CTileTriggerSwitchLogic* FindSwitchLogic(i32 cellKey, TrigLogicId logicType);

    CBrickzLogic* FindBrickStackByCellKey(i32 cellKey);
    CBrickzLogic* FindBrickStackAt(i32 tileX, i32 tileY);

    CGiantRockLogic* GetGiantRock(i32 tileX, i32 tileY);

    CTileTriggerSwitchLogic* AddTriggerSwitch(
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
    );

    i32 Serialize(CArchiver* archive, SerialMode mode, LogicTypeId typeId, i32 payload);

    void* DeserializeLogic(CArchiver* archive, SerialMode mode, LogicTypeId typeId, i32 payload);

    i32 LoadInitialized(CArchiver* archive);
    i32 SaveInitialized(CArchiver* archive);

    void RemoveAll();

    i32 RevealTileContents(i32 tileX, i32 tileY, i32 playerSlot);

    void Term();

    CPtrList m_switchLogics;
    CPtrList m_idleLogics;
    CPtrList m_timedLogics;
    CPtrList m_brickStacks;
    CTileTriggerLogic* m_latchedLeaf;
    b32 m_initialized;
};

static inline i32 CellKey(i32 tileX, i32 tileY) {
    return (tileX * 0x100) + tileY;
}

inline CBrickzLogic* CTriggerMgr::FindBrickStackAt(i32 tileX, i32 tileY) {
    return FindBrickStackByCellKey(CellKey(tileX, tileY));
}

#endif // SRC_GRUNTZ_TRIGGERMGR_H
