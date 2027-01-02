#ifndef SRC_GRUNTZ_TILETRIGGERSWITCHLOGIC_H
#define SRC_GRUNTZ_TILETRIGGERSWITCHLOGIC_H

#include <rva.h>

#include <Gruntz/GameRegistry.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/UnsetCoord.h>
#include <Ints.h>

#include <string.h>

class CTriggerMgr;

class CTileTriggerSwitchLogic {
public:
    RVA(0x00110460, 0x64)
    virtual b32 Init(
        CTriggerMgr* owner,
        i32 typeId,
        i32 tileX,
        i32 tileY,
        i32 cellKey,
        i32 linkedSwitchKeys[],
        b32 active,
        unsigned long damageParam,
        i32 requiredPickupType
    ) {
        if (m_initialized != false) {
            return false;
        }
        if (typeId == TRIGID_EXCLUSIVE_SWITCH && linkedSwitchKeys[0] == 0) {
            return false;
        }
        memcpy(m_linkedSwitchKeys, linkedSwitchKeys, sizeof(m_linkedSwitchKeys));
        return Init(owner, typeId, tileX, tileY, cellKey, active, damageParam, requiredPickupType);
    }
    virtual b32 Init(
        CTriggerMgr* owner,
        i32 typeId,
        i32 tileX,
        i32 tileY,
        i32 cellKey,
        b32 active,
        unsigned long damageParam,
        i32 requiredPickupType
    );
    virtual b32 SetDown();
    virtual b32 SetUp();

    CTileTriggerSwitchLogic();

    ~CTileTriggerSwitchLogic() {
        m_initialized = false;
    }

    b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);
    b32 Save(CArchiver* s);
    b32 Load(CArchiver* s);

    CPoint GetTile() const {
        return m_tile;
    }

    i32 GetTileX() const {
        return m_tile.x;
    }

    i32 GetTileY() const {
        return m_tile.y;
    }

    void SetOwner(CTriggerMgr* owner) {
        m_owner = owner;
    }

    PickupType GetRequiredPickupType() const {
        return m_requiredPickupType;
    }

    i32 GetCellKey() const {
        return m_cellKey;
    }

    TrigLogicId GetType() const {
        return m_typeId;
    }

    void SetType(TrigLogicId type) {
        m_typeId = type;
    }

    TrigLogicId m_typeId;

    CPoint m_tile;
    i32 m_cellKey;
    b32 m_active;
    i32 m_damageParam;
    i32 m_unusedZero;
    b32 m_initialized;

    CTriggerMgr* m_owner;
    PickupType m_requiredPickupType;
    i32 m_linkedSwitchKeys[TILE_TRIGGER_SWITCH_MAX];
};

class CTileMultiTriggerSwitchLogic : public CTileTriggerSwitchLogic {
public:
    CTileMultiTriggerSwitchLogic();

    b32 IsEverySwitchDown();
};

class CTileExclusiveTriggerSwitchLogic : public CTileTriggerSwitchLogic {
public:
    virtual b32 SetDown() OVERRIDE;

    CTileExclusiveTriggerSwitchLogic();
};

class CTileSecretTriggerSwitchLogic : public CTileTriggerSwitchLogic {
public:
    virtual b32 SetDown() OVERRIDE;

    CTileSecretTriggerSwitchLogic();
};

class CTileTimeTriggerSwitchLogic : public CTileTriggerSwitchLogic {
public:
    virtual b32 SetDown() OVERRIDE;

    virtual b32 SetUp() OVERRIDE;

    CTileTimeTriggerSwitchLogic();
};

class CCheckpointTriggerSwitchLogic : public CTileTriggerSwitchLogic {
public:
    virtual b32 SetDown() OVERRIDE;

    virtual b32 SetUp() OVERRIDE;

    CCheckpointTriggerSwitchLogic();

    b32 IsEverySwitchDown();

    virtual b32 Init(
        CTriggerMgr* owner,
        i32 typeId,
        i32 tileX,
        i32 tileY,
        i32 cellKey,
        i32 linkedSwitchKeys[],
        b32 active,
        unsigned long damageParam,
        i32 requiredPickupType
    ) OVERRIDE;
};

#endif // SRC_GRUNTZ_TILETRIGGERSWITCHLOGIC_H
