#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniAdvanceCursorInline.h>
#include <Gruntz/Explosion.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicEventDispatch.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/Particlez.h>
#include <Gruntz/ResolveNodeInline.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/WwdGameReg.h>
#include <Image/CImage.h>
#include <Wwd/LogicRecordEvent.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <stddef.h>

RVA_DYNINIT(0x00046580, 0x5, s_gruntDirNorth)
RVA_DYNINIT(0x000465a0, 0x1a, s_gruntDirNorth)
RVA_DYNINIT(0x000465d0, 0x5, s_gruntDirNorthEast)
RVA_DYNINIT(0x000465f0, 0x1a, s_gruntDirNorthEast)
RVA_DYNINIT(0x00046620, 0x5, s_gruntDirEast)
RVA_DYNINIT(0x00046640, 0x1f, s_gruntDirEast)
RVA_DYNINIT(0x00046670, 0x5, s_gruntDirSouthEast)
RVA_DYNINIT(0x00046690, 0x1a, s_gruntDirSouthEast)
RVA_DYNINIT(0x000466c0, 0x5, s_gruntDirSouth)
RVA_DYNINIT(0x000466e0, 0x1f, s_gruntDirSouth)
RVA_DYNINIT(0x00046710, 0x5, s_gruntDirSouthWest)
RVA_DYNINIT(0x00046730, 0x1f, s_gruntDirSouthWest)
RVA_DYNINIT(0x00046760, 0x5, s_gruntDirWest)
RVA_DYNINIT(0x00046780, 0x1f, s_gruntDirWest)
RVA_DYNINIT(0x000467b0, 0x5, s_gruntDirNorthWest)
RVA_DYNINIT(0x000467d0, 0x17, s_gruntDirNorthWest)
RVA_DYNINIT(0x00046800, 0x5, s_gruntDirCenter)
RVA_DYNINIT(0x00046820, 0x1a, s_gruntDirCenter)

RVA(0x00046850, 0xf1)
i32 DispatchParticlezLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CParticlez)
}

RVA(0x00046990, 0xf1)
i32 DispatchExplosionLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CExplosion)
}

// @early-stop
RVA(0x00046ad0, 0x15e)
CParticlez::CParticlez(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SET_ANIMATION_ACT("A");
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_ACTOR_BEHIND);
    m_object->m_dirty.Validate();
}

RVA_DYNINIT(0x00046c90, 0xa, CActRegPool<CParticlez>::s_table)
RVA_DYNINIT(0x00046cb0, 0x15, CActRegPool<CParticlez>::s_table)
RVA_DYNINIT(0x00046ce0, 0xe, CActRegPool<CParticlez>::s_table)
RVA_DYNINIT(0x00046d00, 0x1f, CActRegPool<CParticlez>::s_table)
template<> DATA(0x00244870)
CActReg CActRegPool<CParticlez>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00046d30, 0x102)
void CParticlez::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
}

RVA(0x00046e90, 0x18d)
void CParticlez::RegisterActs() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CParticlez>::s_table[id] = static_cast<i32 (CUserLogic::*)()>(&CParticlez::Update);
}

RVA(0x00047090, 0x39)
i32 CParticlez::Update() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    CWwdSpriteObject* o = m_wwdObject;
    if (o->GetAnimationCursor().IsComplete()) {
        o->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

// @early-stop
RVA(0x000470e0, 0x16b)
CExplosion::CExplosion(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetImageSetByName("GAME_EXPLOSION");
    SET_ANIMATION_ACT("A");
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_OVERLAY);
    m_object->m_dirty.Validate();
}

RVA_DYNINIT(0x000472b0, 0xa, CActRegPool<CExplosion>::s_table)
RVA_DYNINIT(0x000472d0, 0x15, CActRegPool<CExplosion>::s_table)
RVA_DYNINIT(0x00047300, 0xe, CActRegPool<CExplosion>::s_table)
RVA_DYNINIT(0x00047320, 0x1f, CActRegPool<CExplosion>::s_table)
template<> DATA(0x002447f8)
CActReg CActRegPool<CExplosion>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00047350, 0x102)
void CExplosion::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000474b0, 0x18d)
void RegisterExplosionActions() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CExplosion>::s_table[id] = static_cast<CActHandler>(&CExplosion::Update);
}

// @early-stop
RVA(0x000476b0, 0x69)
i32 CExplosion::Update() {
    if (m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta) == 1) {
        CWwdSpriteObject* t = m_object;
        if (t->GetScore() == 1) {
            g_gameReg->GetTriggerMgr()
                ->ApplyExplosion(t->m_screenX, t->m_screenY, 1, t->GetSmarts());
        }
    }
    MARK_OBJECT_COMPLETE_IF(m_wwdObject->GetAnimationCursor().IsComplete())
    return 0;
}
