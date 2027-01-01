#ifndef TILETRIGGERLOGIC_H
#define TILETRIGGERLOGIC_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/TileCollisionKind.h>
#include <Ints.h>

#include <string.h>

class CTriggerMgr;
struct tagRECT;

GZ_ENUM_BEGIN(TrigLogicId)
    TRIGID_ANY = 0,
    TRIGID_TOGGLE_SWITCH = 1,
    TRIGID_HOLD_SWITCH = 2,
    TRIGID_MULTI_SWITCH = 3,
    TRIGID_EXCLUSIVE_SWITCH = 4,
    TRIGID_ONCE_ONLY_SWITCH = 5,
    TRIGID_SECRET_SWITCH = 6,
    TRIGID_TIME_SWITCH = 7,
    TRIGID_CHECKPOINT_SWITCH = 8,
    TRIGID_TILE_TRIGGER = 0x15,
    TRIGID_GIANT_ROCK = 0x16,
    TRIGID_TIME_TRIGGER = 0x17,
    TRIGID_CRUMBLE_TRIGGER = 0x18,
    TRIGID_SECRET_TRIGGER = 0x19,
    TRIGID_COVERED_POWERUP = 0x1a
GZ_ENUM_END(TrigLogicId)

GZ_ENUM_BEGIN(TrigErrClass)
    TRIGERR_LOOKUP_MISS = 0x80dd,
    TRIGERR_LINK_BROKEN = 0x80de
GZ_ENUM_END(TrigErrClass)

GZ_ENUM_BEGIN(TrigErrSite)
    TRIGSITE_WIRE_TIME_SWITCH = 0x3eb,
    TRIGSITE_WIRE_TIME_TRIGGER = 0x3ec,
    TRIGSITE_WIRE_SECRET_SWITCH = 0x3ed,
    TRIGSITE_WIRE_SECRET_TRIGGER = 0x3ee,
    TRIGSITE_WIRE_SWITCH = 0x3ef,
    TRIGSITE_WIRE_TRIGGER = 0x3f0,
    TRIGSITE_WIRE_MULTI_SWITCH = 0x3f1,
    TRIGSITE_WIRE_MULTI_TRIGGER = 0x3f2,
    TRIGSITE_WIRE_EXCLUSIVE_SWITCH = 0x3f3,
    TRIGSITE_WIRE_EXCLUSIVE_TRIGGER = 0x3f4,
    TRIGSITE_WIRE_CHECKPOINT = 0x3f5,
    TRIGSITE_WIRE_CHECKPOINT_TRIGGER = 0x3f6,
    TRIGSITE_ARRIVAL_GIANT_ROCK = 0x3fe,

    TRIGSITE_APPLY_TIME_SWITCH = 0x3f7,
    TRIGSITE_APPLY_TOGGLE_SWITCH = 0x3f8,
    TRIGSITE_APPLY_HOLD_SWITCH = 0x3f9,
    TRIGSITE_APPLY_HOLD_TRIGGER = 0x3fa,
    TRIGSITE_APPLY_MULTI_SWITCH = 0x3fb,
    TRIGSITE_APPLY_MULTI_TRIGGER = 0x3fc,
    TRIGSITE_APPLY_CHECKPOINT = 0x3fd,
    TRIGSITE_ROCK_SCAN_MISS = 0x403,
    TRIGSITE_CHECKPOINTTRIGGER_KEY_MISS = 0x44c,
    TRIGSITE_MULTI_NO_TRIGGER = 0x44d,
    TRIGSITE_MULTI_KEY_MISS = 0x44e,
    TRIGSITE_EXCLUSIVE_KEY_MISS = 0x44f,
    TRIGSITE_EXCLUSIVE_NO_TRIGGER = 0x450,
    TRIGSITE_SECRET_NO_TILE = 0x451,
    TRIGSITE_CHECKPOINT_NO_TRIGGER = 0x452,
    TRIGSITE_CHECKPOINT_KEY_MISS = 0x453
GZ_ENUM_END(TrigErrSite)

GZ_ENUM_CONST_BEGIN(TileTriggerLimits)
    TILE_TRIGGER_SWITCH_MAX = 24
GZ_ENUM_CONST_END(TileTriggerLimits)

GZ_ENUM_CONST_BEGIN(TimedSequenceState)
    TIMED_SEQUENCE_IDLE = -1,
    TIMED_SEQUENCE_DONE = 0,
    TIMED_SEQUENCE_RUNNING = 1
GZ_ENUM_CONST_END(TimedSequenceState)

class CTileTriggerLogic {
public:
    CTileTriggerLogic();
    ~CTileTriggerLogic() {
        m_initialized = false;
    }

    virtual b32 Toggle();

    b32 Start();

    i32 Update(unsigned long unusedFrameDelta);

    b32 HasLinkKey(i32 key);

    void PlaySoundA(i32 type);

    b32 Build(
        CTriggerMgr* owner,
        TrigLogicId typeTag,
        i32 tileX,
        i32 tileY,
        i32 cellKey,
        const RECT* rects,
        i32 tileToken,
        i32 dutyOnSpan,
        i32 leadInSpan,
        i32 dutyOffSpan
    ) {
        if (m_initialized != false) {
            return false;
        }
        memcpy(m_linkKeys, rects, sizeof(m_linkKeys));
        return Setup(
            owner,
            typeTag,
            tileX,
            tileY,
            cellKey,
            tileToken,
            dutyOnSpan,
            leadInSpan,
            dutyOffSpan
        );
    }

    b32 Setup(
        CTriggerMgr* owner,
        TrigLogicId typeTag,
        i32 tileX,
        i32 tileY,
        i32 cellKey,
        i32 tileToken,
        i32 dutyOnSpan,
        i32 leadInSpan,
        i32 dutyOffSpan
    ) {
        if (m_initialized != false) {
            return false;
        }
        m_typeId = typeTag;
        m_tileX = tileX;
        m_tileY = tileY;
        m_cellKey = cellKey;
        m_owner = owner;
        m_initialized = true;
        m_startClock = g_frameTime;
        m_dutyOn = false;
        m_dutyOnSpan = dutyOnSpan;
        m_replacementTile = tileToken;
        m_leadInSpan = leadInSpan;
        m_dutyOffSpan = dutyOffSpan;
        if (typeTag != TRIGID_COVERED_POWERUP && m_dutyOffSpan == 0) {
            m_dutyOffSpan = dutyOnSpan;
        }
        m_startClock = g_frameTime;
        return true;
    }

    b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);
    b32 Save(CArchiver* s);
    b32 Load(CArchiver* s);

    const i32* GetLinkKeys() const {
        return m_linkKeys;
    }

    i32 GetReplacementTile() const {
        return m_replacementTile;
    }

    i32 GetTileX() const {
        return m_tileX;
    }

    i32 GetTileY() const {
        return m_tileY;
    }

    void SetOwner(CTriggerMgr* owner) {
        m_owner = owner;
    }

    void SetType(TrigLogicId type) {
        m_typeId = type;
    }

    TrigLogicId m_typeId;
    i32 m_tileX;
    i32 m_tileY;
    i32 m_cellKey;
    // @identity-TODO: these words are separate Serialize/Deserialize records;
    // trigger initialization and updates do not reveal their original roles.
    i32 m_reserved14;
    i32 m_reserved18;
    b32 m_initialized;

    CTriggerMgr* m_owner;
    u32 m_startClock;
    u32 m_dutyOnSpan;
    u32 m_leadInSpan;
    u32 m_dutyOffSpan;
    i32 m_replacementTile;
    b32 m_dutyOn;
    i32 m_linkKeys[TILE_TRIGGER_SWITCH_MAX];
};

class CGiantRockLogic : public CTileTriggerLogic {
public:
    CGiantRockLogic();

    b32 Build(
        CTriggerMgr* owner,
        i32 tileX,
        i32 tileY,
        i32 cellKey,
        const i32* replacementTiles,
        PickupType pickupType,
        i32 textId,
        i32 pickupFaceDirection
    ) {
        if (m_initialized != false) {
            return false;
        }
        memcpy(m_replacementTiles, replacementTiles, sizeof(m_replacementTiles));
        m_pickupType = pickupType;
        m_textId = textId;
        m_typeId = TRIGID_GIANT_ROCK;
        m_tileX = tileX;
        m_tileY = tileY;
        m_cellKey = cellKey;
        m_owner = owner;
        m_initialized = true;
        m_startClock = g_frameTime;
        m_dutyOn = false;
        m_dutyOnSpan = 0;
        m_replacementTile = 0;
        m_leadInSpan = 0;
        m_dutyOffSpan = 0;
        m_startClock = g_frameTime;
        m_dutyOffSpan = pickupFaceDirection;
        return true;
    }

    b32 Destroy();

    b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);
    b32 Save(CArchiver* s);
    b32 Load(CArchiver* s);

    i32 m_replacementTiles[9];
    PickupType m_pickupType;
    i32 m_textId;
};

class CCoveredPowerupLogic : public CTileTriggerLogic {
public:
    CCoveredPowerupLogic();

    b32 Destroy(i32 tileKind);

    PickupType GetPickupType() const {
        return static_cast<PickupType>(m_dutyOnSpan);
    }

    i32 GetTextId() const {
        return static_cast<i32>(m_leadInSpan);
    }

    i32 GetPickupFaceDirection() const {
        return static_cast<i32>(m_dutyOffSpan);
    }
};

class CTileTimeTriggerLogic : public CTileTriggerLogic {
public:
    CTileTimeTriggerLogic();
};

class CTileSecretTriggerLogic : public CTileTriggerLogic {
public:
    virtual b32 Toggle() OVERRIDE;

    CTileSecretTriggerLogic();
};

#endif // TILETRIGGERLOGIC_H
