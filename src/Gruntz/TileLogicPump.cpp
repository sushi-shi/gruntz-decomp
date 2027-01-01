#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/AniAdvance.h>
#include <DDrawMgr/DDrawWorkerHost.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniAdvanceCursorInline.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/AniElementInline.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CBrickz.h>
#include <Gruntz/CheckpointTrigger.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntCellInline.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/Play.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/TileTrigger.h>
#include <Gruntz/TileTriggerContainer.h>
#include <Gruntz/TileTriggerSwitch.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Gruntz/TileTriggerTransition.h>
#include <Gruntz/Timer.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/VoiceGroupId.h>
#include <Gruntz/VoiceManager.h>
#include <Gruntz/WarpStonePad.h>
#include <Image/CImage.h>
#include <Io/FileMem.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/LogicRecordEvent.h>
#include <ZTools/ZDArray.h>

#include <string.h>

RVA(0x0010cb10, 0xf1)
i32 DispatchTileTriggerLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CTileTrigger)
}

RVA(0x0010cc50, 0xf1)
i32 DispatchTileTriggerSwitchLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CTileTriggerSwitch)
}

RVA(0x0010cd90, 0xf1)
i32 DispatchTileSecretTriggerLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CTileSecretTrigger)
}

RVA(0x0010ced0, 0xf1)
i32 DispatchGiantRockLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CGiantRock)
}

RVA(0x0010d010, 0xf1)
i32 DispatchCoveredPowerupLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CCoveredPowerup)
}

RVA(0x0010d150, 0xf1)
i32 DispatchTileTriggerTransitionLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CTileTriggerTransition)
}

RVA(0x0010d290, 0xf4)
i32 DispatchCheckpointTriggerLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CCheckpointTrigger)
}

RVA(0x0010d3d0, 0xf1)
i32 DispatchBrickzLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CBrickz)
}

RVA(0x0010d510, 0xf1)
i32 DispatchWarpStonePadLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CWarpStonePad)
}

RVA(0x0010d650, 0x16c)
CWarpStonePad::CWarpStonePad(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));
    if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        Hide();
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    SET_ANIMATION_ACT("A");
}

RVA_DYNINIT(0x0010d820, 0xa, CActRegPool<CWarpStonePad>::s_table)
RVA_DYNINIT(0x0010d840, 0x15, CActRegPool<CWarpStonePad>::s_table)
RVA_DYNINIT(0x0010d870, 0xe, CActRegPool<CWarpStonePad>::s_table)
RVA_DYNINIT(0x0010d890, 0x1f, CActRegPool<CWarpStonePad>::s_table)
template<> DATA(0x0024e6a0)
CActReg CActRegPool<CWarpStonePad>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0010d8c0, 0x102)
void CWarpStonePad::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x0010da20, 0x18d)
void CWarpStonePad::RegisterActs() {
    REGISTER_ACT(CActRegPool<CWarpStonePad>::s_table, "A", &CWarpStonePad::AdvanceAnim);
}

RVA(0x0010dc20, 0x3)
i32 CWarpStonePad::AdvanceAnim() {
    return 0;
}

RVA(0x0010dc40, 0x154)
CTileTriggerSwitch::CTileTriggerSwitch(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SET_ANIMATION_ACT("A");

    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));
    Hide();
}

RVA_DYNINIT(0x0010de00, 0xa, CActRegPool<CTileTriggerSwitch>::s_table)
RVA_DYNINIT(0x0010de20, 0x15, CActRegPool<CTileTriggerSwitch>::s_table)
RVA_DYNINIT(0x0010de50, 0xe, CActRegPool<CTileTriggerSwitch>::s_table)
RVA_DYNINIT(0x0010de70, 0x1f, CActRegPool<CTileTriggerSwitch>::s_table)
template<> DATA(0x0024e798)
CActReg CActRegPool<CTileTriggerSwitch>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0010dea0, 0x102)
void CTileTriggerSwitch::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x0010e000, 0x18d)
void CTileTriggerSwitch::RegisterActs() {
    REGISTER_ACT(CActRegPool<CTileTriggerSwitch>::s_table, "A", &CTileTriggerSwitch::AdvanceAnim);
}

RVA(0x0010e200, 0x3)
i32 CTileTriggerSwitch::AdvanceAnim() {
    return 0;
}

// @early-stop
RVA(0x0010e220, 0x17d)
CTileTrigger::CTileTrigger(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SET_ANIMATION_ACT("A");
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));
    Hide();

    i32 tileX = m_object->m_screenX >> TILE_SHIFT_PX;
    i32 tileY = m_object->m_screenY >> TILE_SHIFT_PX;
    m_object->SetSpeedX(tileX);
    m_object->SetSpeedY(tileY);
    m_object->m_id = CellKey(tileX, tileY);
}

RVA_DYNINIT(0x0010e400, 0xa, CActRegPool<CTileTrigger>::s_table)
RVA_DYNINIT(0x0010e420, 0x15, CActRegPool<CTileTrigger>::s_table)
RVA_DYNINIT(0x0010e450, 0xe, CActRegPool<CTileTrigger>::s_table)
RVA_DYNINIT(0x0010e470, 0x1f, CActRegPool<CTileTrigger>::s_table)
template<> DATA(0x0024e810)
CActReg CActRegPool<CTileTrigger>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0010e4a0, 0x102)
void CTileTrigger::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x0010e600, 0x18d)
void CTileTrigger::RegisterActs() {
    REGISTER_ACT(CActRegPool<CTileTrigger>::s_table, "A", &CTileTrigger::AdvanceAnim);
}

// @early-stop
RVA(0x0010e800, 0x17d)
CBrickz::CBrickz(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SET_ANIMATION_ACT("A");
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));
    Hide();

    i32 tileX = m_object->m_screenX >> TILE_SHIFT_PX;
    i32 tileY = m_object->m_screenY >> TILE_SHIFT_PX;
    m_object->SetSpeedX(tileX);
    m_object->SetSpeedY(tileY);
    m_object->m_id = CellKey(tileX, tileY);
}

RVA_DYNINIT(0x0010e9e0, 0xa, CActRegPool<CBrickz>::s_table)
RVA_DYNINIT(0x0010ea00, 0x15, CActRegPool<CBrickz>::s_table)
RVA_DYNINIT(0x0010ea30, 0xe, CActRegPool<CBrickz>::s_table)
RVA_DYNINIT(0x0010ea50, 0x1f, CActRegPool<CBrickz>::s_table)
template<> DATA(0x0024e7c0)
CActReg CActRegPool<CBrickz>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0010ea80, 0x102)
void CBrickz::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x0010ebe0, 0x18d)
void CBrickz::RegisterActs() {
    REGISTER_ACT(CActRegPool<CBrickz>::s_table, "A", &CBrickz::Trigger);
}

RVA(0x0010ede0, 0x3)
i32 CBrickz::Trigger() {
    return 0;
}

RVA(0x0010ee00, 0x3)
i32 CTileTrigger::AdvanceAnim() {
    return 0;
}

// @early-stop
RVA(0x0010ee20, 0x27d)
CCheckpointTrigger::CCheckpointTrigger(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SET_ANIMATION_ACT("A");
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_NO_HIT));

    m_object->SetSortKey(
        m_object->m_screenY + m_object->GetFrameImage()->GetAnchorY() + SORTKEY_ROLLING_BALL_BASE
    );
    memset(m_switchKeys, 0, sizeof(m_switchKeys));
    if (!m_object->HasMovementBounds()) {
        m_object->m_extent.left = 0;
    }
    if (!m_object->HasHitBounds()) {
        m_object->m_area.left = 0;
    }
    if (!m_object->HasAttackBounds()) {
        m_object->m_switchRect.left = 0;
    }
    if (m_object->m_clip.left == COORD_UNSET) {
        m_object->m_clip.left = 0;
    }
    m_switchKeys[0] = m_object->m_extent.left;
    m_switchKeys[1] = m_object->m_extent.top;
    m_switchKeys[2] = m_object->m_extent.right;
    m_switchKeys[3] = m_object->m_extent.bottom;
    m_switchKeys[4] = m_object->m_area.left;
    m_switchKeys[5] = m_object->m_area.top;
    m_switchKeys[6] = m_object->m_area.right;
    m_switchKeys[7] = m_object->m_area.bottom;
    m_switchKeys[8] = m_object->m_switchRect.left;
    m_switchKeys[9] = m_object->m_switchRect.top;
    m_switchKeys[10] = m_object->m_switchRect.right;
    m_switchKeys[11] = m_object->m_switchRect.bottom;
    m_switchKeys[12] = m_object->m_clip.left;
    m_switchKeys[13] = m_object->m_clip.top;
    m_switchKeys[14] = m_object->m_clip.right;

    b32 found = false;
    m_switchCount = 0;
    while (found == false && m_switchCount < CHECKPOINT_SWITCH_MAX) {
        if (m_switchKeys[m_switchCount] != 0) {
            m_switchCount++;
        } else {
            found = true;
        }
    }
}

RVA_DYNINIT(0x0010f140, 0xa, CActRegPool<CCheckpointTrigger>::s_table)
RVA_DYNINIT(0x0010f160, 0x15, CActRegPool<CCheckpointTrigger>::s_table)
RVA_DYNINIT(0x0010f190, 0xe, CActRegPool<CCheckpointTrigger>::s_table)
RVA_DYNINIT(0x0010f1b0, 0x1f, CActRegPool<CCheckpointTrigger>::s_table)
template<> DATA(0x0024e7e8)
CActReg CActRegPool<CCheckpointTrigger>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0010f1e0, 0x102)
void CCheckpointTrigger::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x0010f340, 0x2ac)
void CCheckpointTrigger::RegisterActs() {
    REGISTER_ACT(CActRegPool<CCheckpointTrigger>::s_table, "A", &CCheckpointTrigger::Unset);
    REGISTER_ACT(CActRegPool<CCheckpointTrigger>::s_table, "B", &CCheckpointTrigger::Set);
}

RVA(0x0010f6a0, 0x235)
i32 CCheckpointTrigger::Unset() {
    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());

    for (i32 i = 0; i < m_switchCount; i++) {
        i32 key = m_switchKeys[i];
        if (key == 0) {
            return 0;
        }
        CTileTriggerSwitchLogic* checkpointSwitch =
            play->GetTileTriggers()->FindSwitchLogic(key, TRIGID_CHECKPOINT_SWITCH_8);
        if (checkpointSwitch == NULL) {
            g_gameReg->ReportError(
                IDX(TRIGERR_LOOKUP_MISS),
                IDX(TRIGSITE_CHECKPOINTTRIGGER_KEY_MISS)
            );
            return 0;
        }
        if (checkpointSwitch->m_active == false) {
            return 0;
        }
    }

    SET_ANIMATION_ACT("B");
    SwitchAnimationByName("GAME_CHECKPOINTFLAGSET", 0);

    if (play->m_levelTimer != NULL) {
        i32 minutes = m_object->GetScore();
        i32 seconds = m_object->GetPoints();
        if (g_gameReg->GetEasyMode() != false && g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
            seconds += seconds;
            minutes += minutes;
            if (seconds > 59) {
                minutes++;
                seconds -= 60;
            }
        }
        play->m_levelTimer->AddTime(minutes, seconds);
    }

    SoundCue* cue =
        static_cast<SoundCue*>(m_wwdObject->GetWorld()->SoundRegistry()->Lookup("GAME_FLAGRISE"));
    if (cue != NULL) {
        cue->PlayIfElapsed(g_soundVolumePercent, 0, 0, false);
    }
    g_gameReg->OnCheckpointReached();

    i32 hi = m_switchCount - 1;

    CGruntzMgr* reg = g_gameReg;
    i32 span = hi + 1;
    i32 pick;
    if (span == 0) {
        if ((GetRandomNumber() & 1)) {
            pick = 0;
        } else {
            pick = hi;
        }
    } else {
        pick = reg->Rand() % span;
    }

    CTileTriggerSwitchLogic* pickedSwitch =
        play->GetTileTriggers()->FindSwitchLogic(m_switchKeys[pick], TRIGID_CHECKPOINT_SWITCH_8);
    if (pickedSwitch == NULL) {
        g_gameReg->ReportError(IDX(TRIGERR_LOOKUP_MISS), IDX(TRIGSITE_CHECKPOINTTRIGGER_KEY_MISS));
        return 0;
    }

    i32 occupant =
        g_gameReg->GetTileGrid()->OccupantAt(pickedSwitch->GetTileX(), pickedSwitch->GetTileY());
    if (occupant == -1) {
        return 0;
    }
    GruntIdentity identity;
    identity.m_playerIndex = GruntIdentity::UnpackPlayerIndex(occupant);
    occupant = GruntIdentity::UnpackUnitIndex(occupant);
    identity.m_unitIndex = occupant;
    CGrunt* grunt = FindGruntByIdentity(g_gameReg, identity);
    if (grunt == NULL) {
        return 0;
    }

    i32 y = grunt->GetSpriteObject()->m_screenY;
    i32 x = grunt->GetSpriteObject()->m_screenX;
    if (PtInRect(g_gameReg->World()->GetLevel()->m_mainPlane->GetPlaneViewRect(), x, y)) {
        g_gameReg->VoiceMgr()->PlayVoice(grunt, VOICE_CHECKPOINT_GOOD, -1, 0, -1, -1);
    }
    return 0;
}

RVA(0x0010f970, 0x17)
i32 CCheckpointTrigger::Set() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    return 0;
}

RVA(0x0010f9a0, 0x8f)
i32 CCheckpointTrigger::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    switch (mode) {
        case SERIAL_LOAD:
            ar->Read(m_switchKeys, sizeof(m_switchKeys));
            ar->Read(&m_switchCount, sizeof(m_switchCount));
            break;
        case SERIAL_SAVE:
            ar->Write(m_switchKeys, sizeof(m_switchKeys));
            ar->Write(&m_switchCount, sizeof(m_switchCount));
            break;
    }
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
}

RVA(0x0010fa60, 0x19)
CTileSecretTrigger::CTileSecretTrigger(CGameObject* obj) : CTileTrigger(obj) {}
RVA(0x0010fa90, 0x19)
CGiantRock::CGiantRock(CGameObject* obj) : CTileTrigger(obj) {}
RVA(0x0010fac0, 0x19)
CCoveredPowerup::CCoveredPowerup(CGameObject* obj) : CTileTrigger(obj) {}

RVA(0x0010faf0, 0x128)
CTileTriggerTransition::CTileTriggerTransition(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_SMALL_ACTIVE_REGION));
    m_object->SetSortKey(0);
}

RVA_DYNINIT(0x0010fc70, 0xa, CActRegPool<CTileTriggerTransition>::s_table)
RVA_DYNINIT(0x0010fc90, 0x15, CActRegPool<CTileTriggerTransition>::s_table)
RVA_DYNINIT(0x0010fcc0, 0xe, CActRegPool<CTileTriggerTransition>::s_table)
RVA_DYNINIT(0x0010fce0, 0x1f, CActRegPool<CTileTriggerTransition>::s_table)
template<> DATA(0x0024e720)
CActReg CActRegPool<CTileTriggerTransition>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0010fd10, 0x102)
void CTileTriggerTransition::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x0010fe70, 0x18d)
void CTileTriggerTransition::RegisterActs() {
    REGISTER_ACT(
        CActRegPool<CTileTriggerTransition>::s_table,
        "A",
        &CTileTriggerTransition::UpdateTransitionAnimation
    );
}

RVA(0x00110070, 0x71)
b32 CTileTriggerTransition::Init(const char* imageSetName, const char* animationName) {
    if (SwitchAnimationByName(animationName, 0) == 0) {
        return false;
    }
    APPLY_FIRST_ANIMATION_FRAME_SPRITE(imageSetName, animation, firstFrame)
    SET_ANIMATION_ACT("A");
    return true;
}

RVA(0x00110110, 0x39)
i32 CTileTriggerTransition::UpdateTransitionAnimation() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    MARK_OBJECT_COMPLETE_IF(m_wwdObject->GetAnimationCursor().IsComplete())
    return 0;
}
