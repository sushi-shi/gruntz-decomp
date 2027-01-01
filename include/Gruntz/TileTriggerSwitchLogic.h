#ifndef SRC_GRUNTZ_TILETRIGGERSWITCHLOGIC_H
#define SRC_GRUNTZ_TILETRIGGERSWITCHLOGIC_H

#include <rva.h>

#include <Gruntz/GameRegistry.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Ints.h>

#include <string.h>

class CTileTriggerContainer;

class CTileTriggerSwitchLogic {
public:
    virtual b32 Setup(
        CTileTriggerContainer* owner,
        TrigLogicId typeId,
        i32 tileX,
        i32 tileY,
        i32 cellKey,
        b32 active,
        i32 damageParam,
        i32 requiredPickupType
    );

    RVA(0x00110460, 0x64)
    virtual b32 BuildSmall(
        CTileTriggerContainer* owner,
        TrigLogicId typeId,
        i32 tileX,
        i32 tileY,
        i32 cellKey,
        const RECT* rect,
        b32 active,
        i32 damageParam,
        i32 requiredPickupType
    ) {
        if (m_initialized != false) {
            return false;
        }
        if (typeId == TRIGID_EXCLUSIVE_SWITCH_4 && rect[0].left == 0) {
            return false;
        }
        memcpy(m_linkedSwitchKeys, rect, sizeof(m_linkedSwitchKeys));
        return Setup(owner, typeId, tileX, tileY, cellKey, active, damageParam, requiredPickupType);
    }
    virtual b32 SwitchDown();
    virtual b32 SwitchUp();

    CTileTriggerSwitchLogic();

    ~CTileTriggerSwitchLogic() {
        m_initialized = false;
    }

    b32 AreMultiSwitchLinksActive();
    b32 AreCheckpointSwitchLinksActive();

    b32 SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload);
    b32 SaveState(CFileMemBase* s);
    b32 LoadState(CFileMemBase* s);

    i32 GetTileX() const {
        return m_tileX;
    }

    i32 GetTileY() const {
        return m_tileY;
    }

    void SetOwner(CTileTriggerContainer* owner) {
        m_owner = owner;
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

    i32 m_tileX;
    i32 m_tileY;
    i32 m_cellKey;
    b32 m_active;
    i32 m_damageParam;
    // @identity-TODO: initialization zeroes this word and SaveState/LoadState stream
    // it; link and checkpoint decisions do not read it.
    i32 m_reserved1c;
    b32 m_initialized;

    CTileTriggerContainer* m_owner;
    i32 m_requiredPickupType;
    i32 m_linkedSwitchKeys[TILE_TRIGGER_SWITCH_MAX];
};

class CTileMultiTriggerSwitchLogic : public CTileTriggerSwitchLogic {
public:
    CTileMultiTriggerSwitchLogic();
};

class CTileExclusiveTriggerSwitchLogic : public CTileTriggerSwitchLogic {
    virtual b32 SwitchDown() OVERRIDE;

public:
    CTileExclusiveTriggerSwitchLogic();
};

class CTileSecretTriggerSwitchLogic : public CTileTriggerSwitchLogic {
    virtual b32 SwitchDown() OVERRIDE;

public:
    CTileSecretTriggerSwitchLogic();
};

class CTileTimeTriggerSwitchLogic : public CTileTriggerSwitchLogic {
    virtual b32 SwitchDown() OVERRIDE;
    virtual b32 SwitchUp() OVERRIDE;

public:
    CTileTimeTriggerSwitchLogic();
};

class CCheckpointTriggerSwitchLogic : public CTileTriggerSwitchLogic {
    virtual b32 SwitchDown() OVERRIDE;
    virtual b32 SwitchUp() OVERRIDE;

public:
    CCheckpointTriggerSwitchLogic();

    virtual b32 BuildSmall(
        CTileTriggerContainer* owner,
        TrigLogicId typeId,
        i32 tileX,
        i32 tileY,
        i32 cellKey,
        const RECT* rect,
        b32 active,
        i32 damageParam,
        i32 requiredPickupType
    ) OVERRIDE;
};

#endif // SRC_GRUNTZ_TILETRIGGERSWITCHLOGIC_H
