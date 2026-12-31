#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntCellInline.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntHealthSprite.h>
#include <Gruntz/GruntPowerupSprite.h>
#include <Gruntz/GruntSelectedSprite.h>
#include <Gruntz/GruntStaminaSprite.h>
#include <Gruntz/GruntToySprite.h>
#include <Gruntz/GruntToyTimeSprite.h>
#include <Gruntz/GruntWingzTimeSprite.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/HealthPct.h>
#include <Gruntz/LightFxMgr.h>
#include <Gruntz/LogicEventDispatch.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/ResolveNodeInline.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Image/CImage.h>
#include <Io/FileMem.h>
#include <Lith/BDefs.h>
#include <Wwd/LogicRecordEvent.h>
#include <ZTools/ZDArray.h>

#include <stddef.h>

RVA(0x0007db20, 0xf1)
i32 DispatchGruntSelectedSpriteLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CGruntSelectedSprite)
}

RVA(0x0007dc60, 0xf1)
i32 DispatchGruntHealthSpriteLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CGruntHealthSprite)
}

RVA(0x0007dda0, 0xf1)
i32 DispatchGruntToySpriteLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CGruntToySprite)
}

RVA(0x0007dee0, 0xf1)
i32 DispatchGruntStaminaSpriteLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CGruntStaminaSprite)
}

RVA(0x0007e020, 0xf1)
i32 DispatchGruntToyTimeSpriteLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CGruntToyTimeSprite)
}

RVA(0x0007e160, 0xf1)
i32 DispatchGruntWingzTimeSpriteLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CGruntWingzTimeSprite)
}

RVA(0x0007e2a0, 0xf1)
i32 DispatchGruntPowerupSpriteLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CGruntPowerupSprite)
}

RVA(0x0007e3e0, 0x178)
CGruntSelectedSprite::CGruntSelectedSprite(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetImageSetByName("GAME_GRUNTSELECTEDSPRITE");
    SwitchAnimationByName("GAME_GRUNTSELECTEDSPRITE", 0);
    SET_ANIMATION_ACT("A");
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_GRUNT_SELECTED);
}

RVA_DYNINIT(0x0007e5c0, 0xa, CActRegPool<CGruntSelectedSprite>::s_table)
RVA_DYNINIT(0x0007e5e0, 0x15, CActRegPool<CGruntSelectedSprite>::s_table)
RVA_DYNINIT(0x0007e610, 0xe, CActRegPool<CGruntSelectedSprite>::s_table)
RVA_DYNINIT(0x0007e630, 0x1f, CActRegPool<CGruntSelectedSprite>::s_table)
template<> DATA(0x00244da8)
CActReg CActRegPool<CGruntSelectedSprite>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0007e660, 0x102)
void CGruntSelectedSprite::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x0007e7c0, 0x18d)
void CGruntSelectedSprite::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CGruntSelectedSprite>::s_table[id]) =
        static_cast<i32 (CUserLogic::*)()>(&CGruntSelectedSprite::Update);
}

RVA(0x0007e9c0, 0x16)
i32 CGruntSelectedSprite::BindToGrunt(GruntIdentity identity) {
    m_gruntIdentity = identity;
    return 1;
}

RVA(0x0007e9f0, 0x5f)
i32 CGruntSelectedSprite::Update() {
    CGrunt* e = g_gameReg->GetTriggerMgr()->UnitAt(
        m_gruntIdentity.m_playerIndex,
        m_gruntIdentity.m_unitIndex
    );
    if (e != NULL && e->IsSelected() != false) {
        m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
        m_object->m_screenX = e->GetSpriteObject()->m_screenX;
        m_object->m_screenY = e->GetSpriteObject()->m_screenY;
    }
    return 0;
}

RVA(0x0007ea70, 0x6f)
i32 CGruntSelectedSprite::SerializeDispatch(
    CFileMemBase* arc,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    CFileMemBase* sa = static_cast<CFileMemBase*>(arc);

    if (mode != SERIAL_SAVE) {
        if (mode == SERIAL_LOAD) {
            sa->Read(&m_gruntIdentity, sizeof(m_gruntIdentity));
        }
    } else {
        sa->Write(&m_gruntIdentity, sizeof(m_gruntIdentity));
    }
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_FROM(arc, sa, mode, typeId, object)
}

RVA(0x0007eb00, 0x170)
CGruntHealthSprite::CGruntHealthSprite(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetImageFrameByName("GAME_GRUNTHEALTHSPRITE", 1);
    SET_ANIMATION_ACT("A");
    m_displayedValue = HEALTH_FULL;
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_GRUNT_HUD);
    m_yOffset = -0x19;
}

RVA_DYNINIT(0x0007ecd0, 0xa, CActRegPool<CGruntHealthSprite>::s_table)
RVA_DYNINIT(0x0007ecf0, 0x15, CActRegPool<CGruntHealthSprite>::s_table)
RVA_DYNINIT(0x0007ed20, 0xe, CActRegPool<CGruntHealthSprite>::s_table)
RVA_DYNINIT(0x0007ed40, 0x1f, CActRegPool<CGruntHealthSprite>::s_table)
template<> DATA(0x00244d80)
CActReg CActRegPool<CGruntHealthSprite>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0007ed70, 0x102)
void CGruntHealthSprite::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x0007eed0, 0x18d)
void CGruntHealthSprite::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CGruntHealthSprite>::s_table[id]) =
        static_cast<i32 (CUserLogic::*)()>(&CGruntHealthSprite::HealthUpdate);
}

RVA(0x0007f0d0, 0x6e)
i32 CGruntHealthSprite::BindToGrunt(GruntIdentity identity, i32 displayedValue) {
    m_gruntIdentity = identity;
    i32 slot = 0x15 - ROUND(static_cast<double>(displayedValue) * 0.2);
    m_object->SetImageFrame(slot);
    m_displayedValue = displayedValue;
    return 1;
}

RVA(0x0007f160, 0xd)
i32 CGruntHealthSprite::GetDisplayedValue(CGrunt* g) {
    return g->GetHealth();
}

RVA(0x0007f180, 0xb4)
i32 CGruntHealthSprite::HealthUpdate() {
    CGrunt* e = g_gameReg->GetTriggerMgr()->UnitAt(
        m_gruntIdentity.m_playerIndex,
        m_gruntIdentity.m_unitIndex
    );
    if (e == NULL) {
        return 0;
    }
    i32 result = GetDisplayedValue(e);
    if (m_displayedValue != result) {
        i32 slot = 0x15 - ROUND(static_cast<double>(result) * 0.2);
        m_object->SetImageFrame(slot);
        m_displayedValue = result;
    }
    m_object->m_screenX = e->GetSpriteObject()->m_screenX;
    m_object->m_screenY = m_yOffset + e->GetSpriteObject()->m_screenY;
    return 0;
}

RVA(0x0007f270, 0xa3)
i32 CGruntHealthSprite::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_gruntIdentity, sizeof(m_gruntIdentity));
            ar->Write(&m_displayedValue, sizeof(m_displayedValue));
            ar->Write(&m_yOffset, sizeof(m_yOffset));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_gruntIdentity, sizeof(m_gruntIdentity));
            ar->Read(&m_displayedValue, sizeof(m_displayedValue));
            ar->Read(&m_yOffset, sizeof(m_yOffset));
            break;
    }
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
}

RVA(0x0007f350, 0x16a)
CGruntToySprite::CGruntToySprite(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetImageFrameByName("GAME_STATUSBAR_TABZ_STATZTAB_SMALLICONZ", 0);
    SET_ANIMATION_ACT("A");
    Hide();
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_GRUNT_HUD);
    m_lastLayer = PICKUP_NONE;
}

RVA_DYNINIT(0x0007f520, 0xa, CActRegPool<CGruntToySprite>::s_table)
RVA_DYNINIT(0x0007f540, 0x15, CActRegPool<CGruntToySprite>::s_table)
RVA_DYNINIT(0x0007f570, 0xe, CActRegPool<CGruntToySprite>::s_table)
RVA_DYNINIT(0x0007f590, 0x1f, CActRegPool<CGruntToySprite>::s_table)
template<> DATA(0x00244d58)
CActReg CActRegPool<CGruntToySprite>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0007f5c0, 0x102)
void CGruntToySprite::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x0007f720, 0x18d)
void CGruntToySprite::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CGruntToySprite>::s_table[id]) =
        static_cast<i32 (CUserLogic::*)()>(&CGruntToySprite::Update);
}

RVA(0x0007f920, 0x21)
i32 CGruntToySprite::BindToGrunt(GruntIdentity identity) {
    m_gruntIdentity = identity;
    m_wwdObject->Show();
    return 1;
}

RVA(0x0007f960, 0x85)
i32 CGruntToySprite::Update() {
    CGrunt* e = g_gameReg->GetTriggerMgr()->UnitAt(
        m_gruntIdentity.m_playerIndex,
        m_gruntIdentity.m_unitIndex
    );
    if (e == NULL) {
        return 0;
    }
    PickupType layer = e->GetCarriedToyType();
    if (m_lastLayer != layer) {
        m_lastLayer = layer;
        m_object->SetImageFrame(IDX(layer));
    }
    SET_SCREEN_POS(
        m_object,
        e->GetSpriteObject()->m_screenX,
        e->GetSpriteObject()->m_screenY - 0x20
    );
    return 0;
}

RVA(0x0007fa20, 0x89)
i32 CGruntToySprite::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_gruntIdentity, sizeof(m_gruntIdentity));
            ar->Write(&m_lastLayer, sizeof(m_lastLayer));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_gruntIdentity, sizeof(m_gruntIdentity));
            ar->Read(&m_lastLayer, sizeof(m_lastLayer));
            break;
    }
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
}

RVA(0x0007fae0, 0xa0)
CGruntStaminaSprite::CGruntStaminaSprite(CGameObject* obj) : CGruntHealthSprite(obj) {
    SetImageFrameByName("GAME_GRUNTSTAMINASPRITE", 1);
    SET_ANIMATION_ACT("A");
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_GRUNT_HUD);
    m_displayedValue = HEALTH_FULL;
    m_yOffset = -0x20;
}

RVA(0x0007fbb0, 0xd)
i32 CGruntStaminaSprite::GetDisplayedValue(CGrunt* grunt) {
    return grunt->GetStamina();
}

RVA(0x0007fbd0, 0xa0)
CGruntToyTimeSprite::CGruntToyTimeSprite(CGameObject* obj) : CGruntHealthSprite(obj) {
    SetImageFrameByName("GAME_GRUNTTOYTIMESPRITE", 1);
    SET_ANIMATION_ACT("A");
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_GRUNT_HUD);
    m_displayedValue = 0;
    m_yOffset = -0x20;
}

RVA(0x0007fca0, 0xd)
i32 CGruntToyTimeSprite::GetDisplayedValue(CGrunt* grunt) {
    return grunt->GetToyTimePercent();
}

RVA(0x0007fcc0, 0xa0)
CGruntWingzTimeSprite::CGruntWingzTimeSprite(CGameObject* obj) : CGruntHealthSprite(obj) {
    SetImageFrameByName("GAME_GRUNTWINGZTIMESPRITE", 1);
    SET_ANIMATION_ACT("A");
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_GRUNT_HUD);
    m_displayedValue = 0;
    m_yOffset = -0x26;
}

RVA(0x0007fd90, 0xd)
i32 CGruntWingzTimeSprite::GetDisplayedValue(CGrunt* grunt) {
    return grunt->m_wingzTime;
}

RVA(0x0007fdb0, 0x166)
CGruntPowerupSprite::CGruntPowerupSprite(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetImageSetByName("GAME_LIGHTING_POWERUP");
    SwitchAnimationByName("GAME_CYCLE100", 0);
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_GRUNT_POWERUP);
    Hide();
}

RVA_DYNINIT(0x0007ff80, 0xa, CActRegPool<CGruntPowerupSprite>::s_table)
RVA_DYNINIT(0x0007ffa0, 0x15, CActRegPool<CGruntPowerupSprite>::s_table)
RVA_DYNINIT(0x0007ffd0, 0xe, CActRegPool<CGruntPowerupSprite>::s_table)
RVA_DYNINIT(0x0007fff0, 0x1f, CActRegPool<CGruntPowerupSprite>::s_table)
template<> DATA(0x00244d30)
CActReg CActRegPool<CGruntPowerupSprite>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00080020, 0x102)
void CGruntPowerupSprite::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x00080180, 0x18d)
void CGruntPowerupSprite::RegisterActs() {
    ACT_NAME_ID(id, "A")
    (CActRegPool<CGruntPowerupSprite>::s_table[id]) =
        static_cast<i32 (CUserLogic::*)()>(&CGruntPowerupSprite::Update);
}

RVA(0x00080380, 0x6c)
i32 CGruntPowerupSprite::BindToGrunt(GruntIdentity identity, i32 powerupId) {
    m_gruntIdentity = identity;
    m_powerupId = powerupId;
    CShadeTable* rec = g_gameReg->GetLightFxMgr()->GetShadeTable(powerupId);
    CWwdSpriteObject* r = m_object;
    r->SetDrawFill(SHADE_DST_BY_SRC_16, rec);
    m_wwdObject->Show();
    SET_ANIMATION_ACT("A");
    return 1;
}

RVA(0x00080410, 0x51)
i32 CGruntPowerupSprite::Update() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    CGrunt* e = FindGruntByIdentity(g_gameReg, m_gruntIdentity);
    if (e != NULL) {
        SET_SCREEN_POS(m_object, e->GetSpriteObject()->m_screenX, e->GetSpriteObject()->m_screenY);
    }
    return 0;
}

RVA(0x00080490, 0xbe)
i32 CGruntPowerupSprite::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_gruntIdentity, sizeof(m_gruntIdentity));
            ar->Write(&m_powerupId, sizeof(m_powerupId));
            break;
        case SERIAL_LOAD: {
            ar->Read(&m_gruntIdentity, sizeof(m_gruntIdentity));
            ar->Read(&m_powerupId, sizeof(m_powerupId));
            i32 id = m_powerupId;
            CWwdSpriteObject* r = m_object;
            CShadeTable* v = g_gameReg->GetLightFxMgr()->GetShadeTable(id);
            r->SetDrawFillReversed(SHADE_DST_BY_SRC_16, v);
            break;
        }
    }
    return 1;
}
