#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/ToobSpikez.h>

#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/ObjectCoordInline.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SortKeyLayer.h>
#include <Wap32/TileGeometry.h>
#include <ZTools/ZDArray.h>

#include <stddef.h>

RVA(0x00114480, 0xf1)
i32 ToobSpikez(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CToobSpikez)
}

RVA(0x001145c0, 0x18e)
CToobSpikez::CToobSpikez(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    SwitchAnimationByName("GAME_CYCLE100", 0);
    SET_ANIMATION_ACT("A");
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    m_object->SetSpeedX(ScreenPos(m_object).m_x >> TILE_SHIFT_PX);
    m_object->SetSpeedY(ScreenPos(m_object).m_y >> TILE_SHIFT_PX);
    m_object->SetSortKey(SORTKEY_TOOB_SPIKE);
}

RVA_DYNINIT(0x001147c0, 0xa, CToobSpikez::m_stateMap)
RVA_DYNINIT(0x001147e0, 0x15, CToobSpikez::m_stateMap)
RVA_DYNINIT(0x00114810, 0xe, CToobSpikez::m_stateMap)
RVA_DYNINIT(0x00114830, 0x1f, CToobSpikez::m_stateMap)
DATA(0x0024e978)
CActReg CToobSpikez::m_stateMap(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x00114860, 0x102)
void CToobSpikez::ProcessState(u32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x001149c0, 0x18d)
void CToobSpikez::BuildStateMap() {
    ACT_NAME_ID(id, "A")
    CToobSpikez::m_stateMap[id] = static_cast<CActHandler>(&CToobSpikez::Idle);
}

RVA(0x00114bc0, 0x17)
i32 CToobSpikez::Idle() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    return 0;
}
