#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/CursorSnapSprite.h>

#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/CursorSnapActReg.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/LogicEventDispatch.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/UserLogic.h>
#include <Wwd/LogicRecordEvent.h>

#include <stddef.h>

RVA(0x0003a200, 0xf1)
i32 DispatchCursorSnapSpriteLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CCursorSnapSprite)
}

RVA(0x0003a340, 0x16e)
CCursorSnapSprite::CCursorSnapSprite(CGameObject* obj)
    : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetImageSetByName("GAME_CURSORSNAPSPRITE");
    SwitchAnimationByName("GAME_SINGLEIMAGEANI", 0);
    SET_ANIMATION_ACT("A");
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
    Hide();
}

RVA_DYNINIT(0x0003a510, 0xa, CActRegPool<CCursorSnapSprite>::s_table)
RVA_DYNINIT(0x0003a530, 0x15, CActRegPool<CCursorSnapSprite>::s_table)
RVA_DYNINIT(0x0003a560, 0xe, CActRegPool<CCursorSnapSprite>::s_table)
RVA_DYNINIT(0x0003a580, 0x1f, CActRegPool<CCursorSnapSprite>::s_table)
template<> DATA(0x0022bfa0)
CActReg CActRegPool<CCursorSnapSprite>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x0003a5b0, 0x102)
void CCursorSnapSprite::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x0003a710, 0x18d)
void RegisterCursorSnapActions() {
    ACT_NAME_ID(id, "A")

    CActRegPool<CCursorSnapSprite>::s_table[id] =
        static_cast<CActHandler>(&CCursorSnapSprite::AdvanceAnim);
}

RVA(0x0003a910, 0x17)
i32 CCursorSnapSprite::AdvanceAnim() {
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    return 0;
}
