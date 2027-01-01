#include <Logic/StdAfx.h>

#include <rva.h>

#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/LogicEventDispatch.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Wap/Dynamic.h>

RVA(0x0016e4c0, 0xf)
i32 LogicHit(CDynamic* obj) {
    return obj->GetLogicRecord()->UserLogic()->Hit();
}

RVA(0x0016e4d0, 0xf)
i32 DispatchLogicAttack(CDynamic* obj) {
    return obj->GetLogicRecord()->UserLogic()->Attack();
}

RVA(0x0016e4e0, 0xf)
i32 LogicBump(CDynamic* obj) {
    return obj->GetLogicRecord()->UserLogic()->Bump();
}

RVA(0x0016e4f0, 0x19b)
i32 DispatchLogicEvent(CUserLogic* ar) {
    CString* entry = &g_actNames[ar->m_logicRecord->EventCode()];
    ar->PreprocessState(entry->GetBuffer(0));
    ar->ProcessState(ar->m_logicRecord->EventCode());

    entry = &g_actNames[ar->m_logicRecord->EventCode()];
    ar->PostprocessState(entry->GetBuffer(0));
    return 1;
}
