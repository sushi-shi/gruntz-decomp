#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GruntVoice.h>

#include <Dsndmgr/StreamVoice.h>
#include <Globals.h>
#include <Gruntz/ActId.h>
#include <Gruntz/ActName.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActNames.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntVoiceActReg.h>
#include <Gruntz/GruntVoiceInline.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/HazardLogic.h>
#include <Gruntz/LogicDispatchMacros.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/TileSnapMacros.h>
#include <Gruntz/TileTrigger.h>
#include <Gruntz/VoiceMgr.h>
#include <Gruntz/VoiceTrigger.h>
#include <Utils/MapTyped.h>
#include <Wap/CImage.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/LogicState.h>
#include <Wwd/WorldMgr.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

RVA_DYNINIT(0x00119350, 0x5, N)
RVA_DYNINIT(0x00119370, 0x1a, N)
RVA_DYNINIT(0x001193a0, 0x5, NE)
RVA_DYNINIT(0x001193c0, 0x1a, NE)
RVA_DYNINIT(0x001193f0, 0x5, E)
RVA_DYNINIT(0x00119410, 0x1f, E)
RVA_DYNINIT(0x00119440, 0x5, SE)
RVA_DYNINIT(0x00119460, 0x1a, SE)
RVA_DYNINIT(0x00119490, 0x5, S)
RVA_DYNINIT(0x001194b0, 0x1f, S)
RVA_DYNINIT(0x001194e0, 0x5, SW)
RVA_DYNINIT(0x00119500, 0x1f, SW)
RVA_DYNINIT(0x00119530, 0x5, W)
RVA_DYNINIT(0x00119550, 0x1f, W)
RVA_DYNINIT(0x00119580, 0x5, NW)
RVA_DYNINIT(0x001195a0, 0x17, NW)
RVA_DYNINIT(0x001195d0, 0x5, None)
RVA_DYNINIT(0x001195f0, 0x1a, None)

RVA(0x00119620, 0xf1)
i32 GruntVoice(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CGruntVoice)
}

RVA(0x00119760, 0xf1)
i32 VoiceTrigger(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CVoiceTrigger)
}

RVA(0x001198a0, 0x195)
CGruntVoice::CGruntVoice(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    SetImageSetByName("GAME_EXCLAMATION");
    CSprite* o = m_object;
    o->SetSortKey(SORTKEY_GRUNT_VOICE);
    m_stream = NULL;
    m_playbackTiming.Clear();
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_SKIP_SERIALIZATION_ALWAYS_ACTIVE);
    Hide();
    m_priority = 0;
    SET_ANIMATION_ACT("A");
    m_sourceObjectId = 0;
    m_positionMode = VOICE_INDICATOR_AT_LOGIC_OBJECT;
}

RVA_COMPGEN(0x00119ab0, 0x1e, ??_GCGruntVoice@@UAEPAXI@Z)
RVA_COMPGEN(0x00119ae0, 0x44, ??1CGruntVoice@@UAE@XZ)

RVA(0x00119b50, 0x1ce)
CVoiceTrigger::CVoiceTrigger(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    Hide();
    SET_ANIMATION_ACT("A");
    CENTER_OBJECT_ON_TILE(m_object);
    m_object->m_hitRect.left =
        ScreenPos(m_object).x - (m_object->m_moveRect.left << TILE_SHIFT_PX) - GRUNT_BODY_HALF_PX;
    m_object->m_hitRect.right =
        ScreenPos(m_object).x + (m_object->m_moveRect.right << TILE_SHIFT_PX) + GRUNT_BODY_HALF_PX;
    m_object->m_hitRect.top =
        ScreenPos(m_object).y - (m_object->m_moveRect.top << TILE_SHIFT_PX) - GRUNT_BODY_HALF_PX;
    m_object->m_hitRect.bottom =
        ScreenPos(m_object).y + (m_object->m_moveRect.bottom << TILE_SHIFT_PX) + GRUNT_BODY_HALF_PX;
}

RVA_DYNINIT(0x00119da0, 0xa, CGruntVoice::m_stateMap)
RVA_DYNINIT(0x00119dc0, 0x15, CGruntVoice::m_stateMap)
RVA_DYNINIT(0x00119df0, 0xe, CGruntVoice::m_stateMap)
RVA_DYNINIT(0x00119e10, 0x1f, CGruntVoice::m_stateMap)
DATA(0x002514d8)
CActReg CGruntVoice::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00119e40, 0x102)
void CGruntVoice::ProcessState(u32 actionId) {
    DispatchRegisteredAct(this, actionId);
}

RVA(0x00119fa0, 0x2ac)
void CGruntVoice::BuildStateMap() {
    ACT_NAME_ID(id, "A")
    CGruntVoice::m_stateMap[id] = static_cast<CActHandler>(&CGruntVoice::Idle);

    ACT_NAME_ID(id2, "B")
    CGruntVoice::m_stateMap[id2] = static_cast<CActHandler>(&CGruntVoice::Play);
}

RVA_DYNINIT(0x0011a300, 0xa, CVoiceTrigger::m_stateMap)
RVA_DYNINIT(0x0011a320, 0x15, CVoiceTrigger::m_stateMap)
RVA_DYNINIT(0x0011a350, 0xe, CVoiceTrigger::m_stateMap)
RVA_DYNINIT(0x0011a370, 0x1f, CVoiceTrigger::m_stateMap)
DATA(0x00251500)
CActReg CVoiceTrigger::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0011a3a0, 0x102)
void CVoiceTrigger::ProcessState(u32 actionId) {
    DispatchRegisteredAct(this, actionId);
}

RVA(0x0011a500, 0x18d)
void CVoiceTrigger::BuildStateMap() {
    ACT_NAME_ID(id, "A")
    CVoiceTrigger::m_stateMap[id] = static_cast<i32 (CUserLogic::*)()>(&CVoiceTrigger::Idle);
}

RVA(0x0011a700, 0xae)
i32 CVoiceTrigger::Idle() {
    i32 playerIndex, unitIndex;
    CGrunt* hit = g_pGruntzMgr->GetGruntMgr()->FindGruntInArea(
        m_object->m_screenX,
        m_object->m_screenY,
        &m_object->m_moveRect,
        &playerIndex,
        &unitIndex,
        &m_object->m_hitRect
    );
    if (hit && playerIndex == g_curPlayer) {
        CDynamic* hs = hit->GetSpriteObject();
        i32 hy = hs->m_screenY;
        i32 hx = hs->m_screenX;
        if (::PtInRect(g_pGruntzMgr->GetViewBounds(), hx, hy)) {
            if (g_pGruntzMgr->GetVoiceMgr()->PlayVoice(
                    hit,
                    m_object->GetSmarts(),
                    m_object->GetHealth(),
                    false,
                    VOICE_DEFAULT_PRIORITY,
                    VOICE_DEFAULT_PERCENT
                )) {
                SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            }
        }
    }
    return 0;
}

RVA(0x0011a7e0, 0x6e)

b32 CGruntVoice::BeginPlayback(
    i32 sourceObjectId,
    StreamVoice* stream,
    i32 priority,
    i32 positionMode
) {
    if (stream == NULL) {
        return false;
    }
    m_sourceObjectId = sourceObjectId;
    m_positionMode = positionMode;
    m_stream = stream;
    m_playbackTiming.Start(stream->GetDurationMs());
    m_priority = priority;
    m_previousAnimationActId = m_logicRecord->GetState();
    m_logicRecord->SetState(ActFindId("B"));
    return true;
}

RVA(0x0011a870, 0x38)
void CGruntVoice::Stop() {
    m_stream = NULL;
    SET_ANIMATION_ACT("A");
    m_priority = 0;
    m_sourceObjectId = 0;
}

RVA(0x0011a8c0, 0xf)
i32 CGruntVoice::Idle() {
    m_object->Hide();
    return 0;
}

RVA(0x0011a8e0, 0x198)
i32 CGruntVoice::Play() {
    if (m_stream == NULL || m_playbackTiming.Expired()) {
        m_stream = NULL;
        m_sourceObjectId = 0;
        m_object->Hide();
        SET_ANIMATION_ACT("A");
        m_priority = 0;
        return 0;
    }
    if (m_positionMode == VOICE_INDICATOR_AT_LOGIC_OBJECT) {
        if (PositionIndicatorAtLogicObject()) {
            return 0;
        }
    } else if (PositionIndicatorAtSourceObject()) {
        return 0;
    }
    m_object->Hide();
    return 0;
}
