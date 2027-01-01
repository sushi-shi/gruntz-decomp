#ifndef GRUNTZ_GRUNTZ_TILETRIGGERLOGICINLINE_H
#define GRUNTZ_GRUNTZ_TILETRIGGERLOGICINLINE_H

#include <Gruntz/FrameClock.h>
#include <Gruntz/TileTriggerContainer.h>
#include <Gruntz/TileTriggerLogic.h>

#include <string.h>

__inline b32 CTileTriggerLogic::Build(
    CTileTriggerContainer* owner,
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

__inline b32 CTileTriggerLogic::Setup(
    CTileTriggerContainer* owner,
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
    m_tileY = tileY;
    m_tileX = tileX;
    m_owner = owner;
    m_typeTag = typeTag;
    m_cellKey = cellKey;
    m_initialized = true;
    m_tileToken = tileToken;
    m_startClock = g_frameTime;
    m_leadInSpan = leadInSpan;
    m_dutyOn = false;
    m_dutyOnSpan = dutyOnSpan;
    m_dutyOffSpan = dutyOffSpan;
    if (typeTag != TRIGID_COVERED_POWERUP_26 && m_dutyOffSpan == 0) {
        m_dutyOffSpan = dutyOnSpan;
    }
    m_startClock = g_frameTime;
    return true;
}

__inline b32 CGiantRockLogic::Build(
    CTileTriggerContainer* owner,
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
    m_typeTag = TRIGID_GIANT_ROCK_22;
    m_tileX = tileX;
    m_tileY = tileY;
    m_cellKey = cellKey;
    m_owner = owner;
    m_initialized = true;
    m_startClock = g_frameTime;
    m_dutyOn = false;
    m_dutyOnSpan = 0;
    m_tileToken = 0;
    m_leadInSpan = 0;
    m_dutyOffSpan = 0;
    m_startClock = g_frameTime;
    m_dutyOffSpan = pickupFaceDirection;
    return true;
}

#endif // GRUNTZ_GRUNTZ_TILETRIGGERLOGICINLINE_H
