#include <StdAfx.h>

#include <rva.h>

#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniAdvanceCursorInline.h>
#include <Gruntz/AniCycle.h>
#include <Gruntz/BehindCandy.h>
#include <Gruntz/BehindCandyAni.h>
#include <Gruntz/BigAnimationInline.h>
#include <Gruntz/DoNothing.h>
#include <Gruntz/DoNothingNormal.h>
#include <Gruntz/EyeCandy.h>
#include <Gruntz/EyeCandyAni.h>
#include <Gruntz/FrontCandy.h>
#include <Gruntz/FrontCandyAni.h>
#include <Gruntz/GameIconFlashState.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GuardPoint.h>
#include <Gruntz/LogicFnTable.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/LogicTypeTableInline.h>
#include <Gruntz/MenuSparkle.h>
#include <Gruntz/MenuSparkleSerial.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SimpleAnimation.h>
#include <Gruntz/SingleAnimation.h>
#include <Gruntz/SingleFrameMessage.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/WayPoint.h>
#include <Gruntz/WwdGameReg.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <Rez/FrameClock.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <stddef.h>

RVA(0x000a9a40, 0xf1)
i32 DispatchAniCycleLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CAniCycle)
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000a9b80, 0xf1)
i32 DispatchSingleFrameMessageLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CSingleFrameMessage)
}

RVA(0x000a9cc0, 0xf1)
i32 DispatchDoNothingLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CDoNothing)
}

RVA(0x000a9e00, 0x10c)
i32 DispatchDoNothingNormalLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CDoNothingNormal)
}

RVA(0x000a9f60, 0xf1)
i32 DispatchSimpleAnimationLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CSimpleAnimation)
}

RVA(0x000aa0a0, 0xf1)
i32 DispatchMenuSparkleLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CMenuSparkle)
}

RVA(0x000aa1e0, 0xf1)
i32 DispatchFrontCandyLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CFrontCandy)
}

RVA(0x000aa320, 0xf1)
i32 DispatchBehindCandyLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CBehindCandy)
}

RVA(0x000aa460, 0xf1)
i32 DispatchFrontCandyAniLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CFrontCandyAni)
}

RVA(0x000aa5a0, 0xf1)
i32 DispatchBehindCandyAniLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CBehindCandyAni)
}

RVA(0x000aa6e0, 0xf1)
i32 DispatchEyeCandyLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CEyeCandy)
}

RVA(0x000aa820, 0xf1)
i32 DispatchEyeCandyAniLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CEyeCandyAni)
}

RVA(0x000aa960, 0xf1)
i32 DispatchWayPointLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CWayPoint)
}

RVA(0x000aaaa0, 0xf1)
i32 DispatchSingleAnimationLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CSingleAnimation)
}

RVA(0x000aabe0, 0xf1)
i32 DispatchGuardPointLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CGuardPoint)
}

RVA(0x000aad20, 0x15c)
CAniCycle::CAniCycle(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_SKIP_COLLISION));
    if (m_wwdObject->GetAnimationCursor().GetAnimation() == NULL) {
        SwitchAnimationByName("GAME_CYCLE100", 0);
    }
    SET_ANIMATION_ACT("A");
}

RVA_DYNINIT(0x000aaee0, 0xa, CActRegPool<CAniCycle>::s_table)
RVA_DYNINIT(0x000aaf00, 0x15, CActRegPool<CAniCycle>::s_table)
RVA_DYNINIT(0x000aaf30, 0xe, CActRegPool<CAniCycle>::s_table)
RVA_DYNINIT(0x000aaf50, 0x1f, CActRegPool<CAniCycle>::s_table)
template<> DATA(0x00246088)
CActReg CActRegPool<CAniCycle>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000aaf80, 0x102)
void CAniCycle::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000ab0e0, 0x18d)
void CAniCycle::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CAniCycle>::s_table[id]) = static_cast<CActHandler>(&CAniCycle::AdvanceAnim);
}

RVA(0x000ab2e0, 0x17)
i32 CAniCycle::AdvanceAnim() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    return 0;
}

RVA(0x000ab310, 0x18d)
CSingleFrameMessage::CSingleFrameMessage(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SET_ANIMATION_ACT("A");
    m_object->SetImageFrameByName("GAME_MESSAGEZ", m_wwdObject->m_id);
    CRect bounds;
    {
        RECT frame;
        bounds = *g_gameReg->GetRect(&frame);
    }
    CSize half;
    half.cy = bounds.Height() / 2;
    half.cx = bounds.Width() / 2;
    CPoint center = bounds.TopLeft() + half;
    SET_SCREEN_POS(m_object, center.x, center.y);
}

RVA_DYNINIT(0x000ab510, 0xa, CActRegPool<CSingleFrameMessage>::s_table)
RVA_DYNINIT(0x000ab530, 0x15, CActRegPool<CSingleFrameMessage>::s_table)
RVA_DYNINIT(0x000ab560, 0xe, CActRegPool<CSingleFrameMessage>::s_table)
RVA_DYNINIT(0x000ab580, 0x1f, CActRegPool<CSingleFrameMessage>::s_table)
template<> DATA(0x00245ef0)
CActReg CActRegPool<CSingleFrameMessage>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000ab5b0, 0x102)
void CSingleFrameMessage::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000ab710, 0x18d)
void CSingleFrameMessage::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CSingleFrameMessage>::s_table[id]) =
        static_cast<i32 (CUserLogic::*)()>(&CSingleFrameMessage::AdvanceAnim);
}

RVA(0x000ab910, 0x12)
i32 CSingleFrameMessage::AdvanceAnim() {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    return 0;
}

// @early-stop
RVA(0x000ab940, 0x1b8)
CSimpleAnimation::CSimpleAnimation(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SET_ANIMATION_ACT("A");
    CheckLargeAnimation(this);
}

RVA_DYNINIT(0x000abb70, 0xa, CActRegPool<CSimpleAnimation>::s_table)
RVA_DYNINIT(0x000abb90, 0x15, CActRegPool<CSimpleAnimation>::s_table)
RVA_DYNINIT(0x000abbc0, 0xe, CActRegPool<CSimpleAnimation>::s_table)
RVA_DYNINIT(0x000abbe0, 0x1f, CActRegPool<CSimpleAnimation>::s_table)
template<> DATA(0x00246038)
CActReg CActRegPool<CSimpleAnimation>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000abc10, 0x102)
void CSimpleAnimation::FireActivation(i32 idx) {
    DispatchRegisteredAct(this, idx);
}

RVA(0x000abd70, 0x18d)
void RegisterSimpleAnimLogic() {
    ACT_NAME_ID(idx, "A")
    CActHandler* dslot = &CActRegPool<CSimpleAnimation>::s_table[idx];
    *dslot = static_cast<CActHandler>(&CSimpleAnimation::AdvanceAnim);
}

RVA(0x000abf70, 0x17)
i32 CSimpleAnimation::AdvanceAnim() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    return 0;
}

// @early-stop
RVA(0x000abfa0, 0x1b6)
CFrontCandy::CFrontCandy(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_OVERLAY);
    CheckLargeAnimation(this);
}

// @early-stop
RVA(0x000ac1d0, 0x1a5)
CDoNothing::CDoNothing(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_SKIP_COLLISION));
    CheckLargeAnimation(this);
}

// @early-stop
RVA(0x000ac3f0, 0x1b1)
CBehindCandy::CBehindCandy(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(0);
    CheckLargeAnimation(this);
}

// @early-stop
RVA(0x000ac620, 0x1cf)
CEyeCandy::CEyeCandy(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    CWwdSpriteObject* o = m_object;
    if (o->GetSortKey() == 0 && o->GetFrameImage() != NULL) {
        i32 v = o->m_screenY + o->GetFrameImage()->GetAnchorY() + 0x186a0;
        m_object->SetSortKey(v);
    }
    CheckLargeAnimation(this);
}

// @early-stop
RVA(0x000ac870, 0x20e)
CEyeCandyAni::CEyeCandyAni(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    INITIALIZE_DEFAULT_CYCLE_ANIMATION
    CWwdSpriteObject* o = m_object;
    if (o->GetSortKey() == 0 && o->GetFrameImage() != NULL) {
        i32 v = o->m_screenY + o->GetFrameImage()->GetAnchorY() + 0x186a0;
        m_object->SetSortKey(v);
    }
    CheckLargeAnimation(this);
}

RVA_DYNINIT(0x000acb10, 0xa, CActRegPool<CEyeCandyAni>::s_table)
RVA_DYNINIT(0x000acb30, 0x15, CActRegPool<CEyeCandyAni>::s_table)
RVA_DYNINIT(0x000acb60, 0xe, CActRegPool<CEyeCandyAni>::s_table)
RVA_DYNINIT(0x000acb80, 0x1f, CActRegPool<CEyeCandyAni>::s_table)
template<> DATA(0x00246060)
CActReg CActRegPool<CEyeCandyAni>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000acbb0, 0x102)
void CEyeCandyAni::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000acd10, 0x18d)
void CEyeCandyAni::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CEyeCandyAni>::s_table[id]) =
        static_cast<i32 (CUserLogic::*)()>(&CEyeCandyAni::AdvanceAnim);
}

RVA(0x000acf10, 0x17)
i32 CEyeCandyAni::AdvanceAnim() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    return 0;
}

RVA(0x000acf40, 0x16e)
CFrontCandyAni::CFrontCandyAni(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    INITIALIZE_DEFAULT_CYCLE_ANIMATION
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_OVERLAY);
}

RVA_DYNINIT(0x000ad110, 0xa, CActRegPool<CFrontCandyAni>::s_table)
RVA_DYNINIT(0x000ad130, 0x15, CActRegPool<CFrontCandyAni>::s_table)
RVA_DYNINIT(0x000ad160, 0xe, CActRegPool<CFrontCandyAni>::s_table)
RVA_DYNINIT(0x000ad180, 0x1f, CActRegPool<CFrontCandyAni>::s_table)
template<> DATA(0x002460b0)
CActReg CActRegPool<CFrontCandyAni>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000ad1b0, 0x102)
void CFrontCandyAni::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
}

RVA(0x000ad310, 0x18d)
void CFrontCandyAni::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CFrontCandyAni>::s_table[id]) =
        static_cast<i32 (CUserLogic::*)()>(&CFrontCandyAni::AdvanceAnim);
}

RVA(0x000ad510, 0x17)
i32 CFrontCandyAni::AdvanceAnim() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    return 0;
}

// @early-stop
RVA(0x000ad540, 0x1f0)
CBehindCandyAni::CBehindCandyAni(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    INITIALIZE_DEFAULT_CYCLE_ANIMATION
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(0);
    CheckLargeAnimation(this);
}

RVA_DYNINIT(0x000ad7b0, 0xa, CActRegPool<CBehindCandyAni>::s_table)
RVA_DYNINIT(0x000ad7d0, 0x15, CActRegPool<CBehindCandyAni>::s_table)
RVA_DYNINIT(0x000ad800, 0xe, CActRegPool<CBehindCandyAni>::s_table)
RVA_DYNINIT(0x000ad820, 0x1f, CActRegPool<CBehindCandyAni>::s_table)
template<> DATA(0x00245f98)
CActReg CActRegPool<CBehindCandyAni>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000ad850, 0x102)
void CBehindCandyAni::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000ad9b0, 0x18d)
void CBehindCandyAni::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CBehindCandyAni>::s_table[id]) =
        static_cast<i32 (CUserLogic::*)()>(&CBehindCandyAni::AdvanceAnim);
}

RVA(0x000adbb0, 0x17)
i32 CBehindCandyAni::AdvanceAnim() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    return 0;
}

DATA(0x001ea3d4)
const i32 g_menuSparkleLo = 1000;

DATA(0x001ea3d8)
const i32 g_menuSparkleHi = 5000;

RVA(0x000adbe0, 0x178)
CMenuSparkle::CMenuSparkle(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetImageSetByName("MENU_SPARKLE");
    SwitchAnimationByName("MENU_FORWARD100", 0);
    SET_ANIMATION_ACT("A");
    m_logicRecord->m_sparkleDelay = GetRandom(g_menuSparkleLo, g_menuSparkleHi);
}

RVA_DYNINIT(0x000addc0, 0xa, CActRegPool<CMenuSparkle>::s_table)
RVA_DYNINIT(0x000adde0, 0x15, CActRegPool<CMenuSparkle>::s_table)
RVA_DYNINIT(0x000ade10, 0xe, CActRegPool<CMenuSparkle>::s_table)
RVA_DYNINIT(0x000ade30, 0x1f, CActRegPool<CMenuSparkle>::s_table)
template<> DATA(0x00246010)
CActReg CActRegPool<CMenuSparkle>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000ade60, 0x102)
void CMenuSparkle::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
}

RVA(0x000adfc0, 0x18d)
void RegisterMenuSparkleActions() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CMenuSparkle>::s_table[id] = static_cast<CActHandler>(&CMenuSparkle::AdvanceAnim);
}

RVA(0x000ae1c0, 0xae)
i32 CMenuSparkle::SerializeDispatch(
    CFileMemBase* arc,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (arc == NULL) {
        return 0;
    }

    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(
        static_cast<CFileMemBase*>(arc),
        mode,
        typeId,
        object
    )
    if (mode != SERIAL_SAVE) {
        if (mode != SERIAL_LOAD) {
            return 1;
        }
        // Unsafe archive path: retail passes read-only storage to Read.
        // Writing to the const objects modeled here is undefined behavior and may fault.
        arc->Read(const_cast<i32*>(&g_menuSparkleLo), sizeof(g_menuSparkleLo));
        arc->Read(const_cast<i32*>(&g_menuSparkleHi), sizeof(g_menuSparkleHi));
        return 1;
    }
    arc->Write(&g_menuSparkleLo, sizeof(g_menuSparkleLo));
    arc->Write(&g_menuSparkleHi, sizeof(g_menuSparkleHi));
    return 1;
}

// @early-stop
RVA(0x000ae2a0, 0x8e)
i32 CMenuSparkle::AdvanceAnim() {
    u32 delta = g_frameDelta;
    if (delta >= m_logicRecord->m_sparkleDelay) {
        m_logicRecord->m_sparkleDelay = 0;
    } else {
        m_logicRecord->m_sparkleDelay -= delta;
    }
    if (m_logicRecord->m_sparkleDelay == 0) {
        m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    }
    if (m_wwdObject->GetAnimationCursor().IsComplete()) {
        CAniAdvanceCursor* anim = &m_wwdObject->GetAnimationCursor();
        if (anim != NULL) {
            anim->RestartAnimation(1);
        }
        m_ownerLogicRecord->m_timeDelay = GetRandom(g_menuSparkleLo, g_menuSparkleHi);
    }
    return 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000ae360, 0x6f)
i32 GameIconFlashEffect(CGameObject* obj) {
    CLogicRecord* record = obj->GetLogicRecord();
    GameIconFlashState state = static_cast<GameIconFlashState>(record->EventCode());
    if (state != GAME_ICON_FLASH_IDLE) {
        if (state == GAME_ICON_FLASH_ACTIVE) {
            CAniAdvanceCursor* a = &static_cast<CWwdSpriteObject*>(obj)->GetAnimationCursor();
            a->Advance(g_engineFrameDelta);
            if (a->IsComplete()) {
                obj->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                return 1;
            }
        }
        return 1;
    }
    obj->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_SKIP_COLLISION));
    static_cast<CWwdSpriteObject*>(obj)->SetAnimationByName("GAME_ICONFLASH", 0);
    record->SetEventCode(IDX(GAME_ICON_FLASH_ACTIVE));
    return 1;
}

RVA(0x000ae3f0, 0x18f)
CWayPoint::CWayPoint(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    Hide();
}

RVA(0x000ae5f0, 0x18f)
CGuardPoint::CGuardPoint(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    Hide();
}

RVA(0x000ae7f0, 0x13d)
CSingleAnimation::CSingleAnimation(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_KEEP_ACTIVE));
    SET_ANIMATION_ACT("A");
}

RVA_DYNINIT(0x000ae980, 0xa, CActRegPool<CSingleAnimation>::s_table)
RVA_DYNINIT(0x000ae9a0, 0x15, CActRegPool<CSingleAnimation>::s_table)
RVA_DYNINIT(0x000ae9d0, 0xe, CActRegPool<CSingleAnimation>::s_table)
RVA_DYNINIT(0x000ae9f0, 0x1f, CActRegPool<CSingleAnimation>::s_table)
template<> DATA(0x00245f70)
CActReg CActRegPool<CSingleAnimation>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000aea20, 0x102)
void CSingleAnimation::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000aeb80, 0x18d)
void CSingleAnimation::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CSingleAnimation>::s_table[id]) =
        static_cast<i32 (CUserLogic::*)()>(&CSingleAnimation::AdvanceAnim);
}

RVA(0x000aed80, 0x39)
i32 CSingleAnimation::AdvanceAnim() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    MARK_OBJECT_COMPLETE_IF(m_wwdObject->GetAnimationCursor().IsComplete())
    return 0;
}
