#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/StaticHazard.h>

#include <ButeMgr/ButeMgr.h>
#include <Enums.h>
#include <Gruntz/ActName.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniAdvanceCursorInline.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/AniElementInline.h>
#include <Gruntz/AnimationRegistry.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/LogicEventDispatch.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/Play.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/TileSnapMacros.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Io/FileMem.h>
#include <RectMacros.h>
#include <Utils/MapTyped.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <stddef.h>

RVA(0x000fb660, 0xf1)
i32 DispatchStaticHazardLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CStaticHazard)
}

#define SWITCH_HAZARD_ANIMATION(name)                                                              \
    SwitchAnimationByName(name, 0);                                                                \
    {APPLY_FIRST_ANIMATION_FRAME_SPRITE("LEVEL_STATICHAZARD", animation, record)}

#define UPDATE_HAZARD_TILE_FLAGS(op, mask)                                                         \
    {                                                                                              \
        CMapMgr* grid = g_gameReg->GetTileGrid();                                                  \
        i32 row = m_tileRow;                                                                       \
        i32 col = m_tileCol;                                                                       \
        if (static_cast<u32>(col) < grid->m_width && static_cast<u32>(row) < grid->m_height) {     \
            MAP_CELL_FLAGS_AT_UNCHECKED(grid, col, row) op mask;                                   \
        }                                                                                          \
    }

// @early-stop
RVA(0x000fb7a0, 0x2f0)
CStaticHazard::CStaticHazard(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {

    SWITCH_HAZARD_ANIMATION("LEVEL_STATICHAZARDIDLE")

    SNAP_OBJECT_TO_TILE_CENTER(m_object);
    m_object->SetSortKey(0);
    m_tileCol = m_object->m_screenX >> TILE_SHIFT_PX;
    m_tileRow = m_object->m_screenY >> TILE_SHIFT_PX;
    m_object->SetHealth(0);
    switch (g_gameReg->GetCurrentState()->m_levelArea) {
        case AREA_TROUBLE_IN_THE_TROPICZ:
        case AREA_HIGH_ON_SWEETZ:
        case AREA_MINIATURE_MASTERZ:
        case AREA_GRUNTZ_IN_SPACE:
            m_object->SetHealth(m_object->m_screenY + SORTKEY_ROLLING_BALL_BASE + TILE_HALF_PX);
            break;
        default:
            break;
    }
    m_object->m_area.left = m_object->m_screenX - HAZARD_AREA_HALF_PX;
    m_object->m_area.right = m_object->m_area.left + 2 * HAZARD_AREA_HALF_PX;
    m_object->m_area.top = m_object->m_screenY - HAZARD_AREA_HALF_PX;
    m_object->m_area.bottom = m_object->m_area.top + 2 * HAZARD_AREA_HALF_PX;
    SET_ANIMATION_ACT("A");
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
    m_object->m_animationCursor.SetConsumeAnimationEvents(false);
    m_object->SetSmarts(IDX(g_areaHazardDeath));
    m_activeWindow = 0;
    m_idleWindow = m_object->GetDamage();
    m_pulseEpoch = g_frameTime;
    CAnimationSequence* entry = MapFind<CAnimationSequence>(
        g_gameReg->World()->GetAnimationRegistry()->m_animations,
        "LEVEL_STATICHAZARDGO"
    );
    if (entry != NULL) {
        i32 durationMs = entry->GetDurationMs();
        m_activeWindow = g_buteMgr.GetInt("Hazardz", "AniPad", 100) + durationMs;
    } else {
        g_gameReg->ReportError(IDX(IDS_DEFAULT_ERROR), 0x461);
    }
    if (m_object->GetDamage() == 0) {
        m_idleWindow = m_activeWindow;
    }
}

RVA_DYNINIT(0x000fbb50, 0xa, CActRegPool<CStaticHazard>::s_table)
RVA_DYNINIT(0x000fbb70, 0x15, CActRegPool<CStaticHazard>::s_table)
RVA_DYNINIT(0x000fbba0, 0xe, CActRegPool<CStaticHazard>::s_table)
RVA_DYNINIT(0x000fbbc0, 0x1f, CActRegPool<CStaticHazard>::s_table)
template<> DATA(0x0024e3d0)
CActReg CActRegPool<CStaticHazard>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000fbbf0, 0x102)
void CStaticHazard::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000fbd50, 0x2ac)
void CStaticHazard::RegisterActs() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CStaticHazard>::s_table[id] =
        static_cast<CActHandler>(&CStaticHazard::UpdateIdleState);

    ACT_NAME_ID(id2, "B")
    CActRegPool<CStaticHazard>::s_table[id2] =
        static_cast<CActHandler>(&CStaticHazard::UpdateActiveState);
}

RVA(0x000fc0b0, 0xb2)
i32 CStaticHazard::UpdateIdleState() {
    if (g_gameReg->GetEasyMode() != false && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        return 0;
    }
    u32 phase = g_frameTime - m_pulseEpoch;
    u32 startDelay = m_object->GetPoints();
    if (phase <= startDelay) {
        return 0;
    }
    phase -= startDelay;
    if (phase % (m_idleWindow + m_activeWindow) > m_activeWindow) {
        return 0;
    }
    m_fired = true;
    SWITCH_HAZARD_ANIMATION("LEVEL_STATICHAZARDGO")
    SET_ANIMATION_ACT("B");
    return 0;
}

RVA(0x000fc1a0, 0x33b)
i32 CStaticHazard::UpdateActiveState() {
    u32 phase =
        (g_frameTime - m_pulseEpoch - m_object->GetPoints()) % (m_idleWindow + m_activeWindow);
    if (phase > m_activeWindow) {

        if (m_fired != false) {

            if (m_object->GetDamage() == 0) {

                SWITCH_HAZARD_ANIMATION("LEVEL_STATICHAZARDGO")
                m_object->SetSortKey(0);
                m_fired = false;
                return 0;
            }

            SET_ANIMATION_ACT("A");
            SWITCH_HAZARD_ANIMATION("LEVEL_STATICHAZARDIDLE")
            m_object->SetSortKey(0);

            UPDATE_HAZARD_TILE_FLAGS(&=, ~0x8000000)
            return 0;
        }
    } else if (m_fired == false && m_object->GetDamage() == 0) {

        SWITCH_HAZARD_ANIMATION("LEVEL_STATICHAZARDGO")
        m_object->SetSortKey(0);
        m_fired = true;
        return 0;
    }

    if (m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta) == ANIM_EVENT_EFFECT_FRAME) {
        i32 playerIndex;
        i32 unitIndex;
        CGrunt* victim = g_gameReg->GetTriggerMgr()->FindGruntAtPoint(
            m_object->m_screenX,
            m_object->m_screenY,
            &playerIndex,
            &unitIndex,
            false
        );
        if (victim != NULL) {
            g_gameReg->GetTriggerMgr()->StartUnitDeath(
                playerIndex,
                unitIndex,
                static_cast<GruntDeathType>(m_object->GetSmarts()),
                -1
            );
        }
        m_object->SetSortKey(m_object->GetHealth());
        UPDATE_HAZARD_TILE_FLAGS(|=, 0x8000000)
    } else {
        UPDATE_HAZARD_TILE_FLAGS(&=, ~0x8000000)
        m_object->SetSortKey(0);
    }
    if (m_wwdObject->GetAnimationCursor().IsComplete()) {
        SWITCH_HAZARD_ANIMATION("LEVEL_STATICHAZARDIDLE")
        UPDATE_HAZARD_TILE_FLAGS(&=, ~0x8000000)
    }
    return 0;
}

RVA(0x000fc5b0, 0xf5)
b32 CStaticHazard::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_pulseEpoch, sizeof(m_pulseEpoch));
            ar->Write(&m_activeWindow, sizeof(m_activeWindow));
            ar->Write(&m_idleWindow, sizeof(m_idleWindow));
            ar->Write(&m_fired, sizeof(m_fired));
            ar->Write(&m_tileCol, sizeof(m_tileCol));
            ar->Write(&m_tileRow, sizeof(m_tileRow));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_pulseEpoch, sizeof(m_pulseEpoch));
            ar->Read(&m_activeWindow, sizeof(m_activeWindow));
            ar->Read(&m_idleWindow, sizeof(m_idleWindow));
            ar->Read(&m_fired, sizeof(m_fired));
            ar->Read(&m_tileCol, sizeof(m_tileCol));
            ar->Read(&m_tileRow, sizeof(m_tileRow));
            break;
    }
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
}
