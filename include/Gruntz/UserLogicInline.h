#ifndef GRUNTZ_GRUNTZ_USERLOGICINLINE_H
#define GRUNTZ_GRUNTZ_USERLOGICINLINE_H

#include <rva.h>

#include <Logic/LogicEventDispatch.h>
#include <Logic/UserLogic.h>
#include <Wap/Wap.h>
#include <Wwd/LogicMgrFindInline.h>

RVA(0x00008a40, 0xc8)
inline void CUserLogic::BuildLogicTypeTable(CDynamic* obj) {
    if (!obj->GetWorld()->GetLogicMgr()->GetLogic("LogicHit")) {
        obj->GetWorld()->GetLogicMgr()->AddLogic(
            LogicHit,
            "LogicHit",
            IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
        );
    }
    if (!obj->GetWorld()->GetLogicMgr()->GetLogic("LogicAttack")) {
        obj->GetWorld()->GetLogicMgr()->AddLogic(
            LogicAttack,
            "LogicAttack",
            IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
        );
    }
    if (!obj->GetWorld()->GetLogicMgr()->GetLogic("LogicBump")) {
        obj->GetWorld()->GetLogicMgr()->AddLogic(
            LogicBump,
            "LogicBump",
            IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)
        );
    }
}

RVA(0x00008b50, 0x3)
inline void CUserLogic::PreprocessState(char* animationActName) {}

RVA(0x00008b70, 0x3)
inline void CUserLogic::ProcessState(u32) {}

RVA(0x00008b90, 0x40)
inline void CUserLogic::PostprocessState(char*) {
    if (m_deferredCallback == NULL) {
        return;
    }
    if (m_gatedCallback != NULL && m_logicRecord->GetState() == m_gatedCallbackCode) {
        (this->*m_gatedCallback)();
        m_gatedCallback = NULL;
    }
    (this->*m_deferredCallback)();
    m_deferredCallback = NULL;
    m_gatedCallbackCode = IDX(ACT_NONE);
}

RVA(0x00008be0, 0x1)
inline CWapX::~CWapX() {}

#endif // GRUNTZ_GRUNTZ_USERLOGICINLINE_H
