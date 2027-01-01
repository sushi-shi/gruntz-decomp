#ifndef GRUNTZ_LOGICTYPETABLEINLINE_H
#define GRUNTZ_LOGICTYPETABLEINLINE_H

#include <rva.h>

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/LogicMgrFindInline.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/UserLogic.h>

RVA(0x00008a40, 0xc8)
inline void CUserLogic::BuildLogicTypeTable(CDynamic* obj) {
    if (!obj->GetWorld()->GetLogicRegistry()->FindTemplate("LogicHit")) {
        obj->GetWorld()->GetLogicRegistry()->RegisterLogicType(LogicHit, "LogicHit", 2);
    }
    if (!obj->GetWorld()->GetLogicRegistry()->FindTemplate("LogicAttack")) {
        obj->GetWorld()->GetLogicRegistry()->RegisterLogicType(
            DispatchLogicAttack,
            "LogicAttack",
            2
        );
    }
    if (!obj->GetWorld()->GetLogicRegistry()->FindTemplate("LogicBump")) {
        obj->GetWorld()->GetLogicRegistry()->RegisterLogicType(LogicBump, "LogicBump", 2);
    }
}

RVA(0x00008b50, 0x3)
inline void CUserLogic::StepBehavior(char* animationActName) {}

RVA(0x00008b70, 0x3)
inline void CUserLogic::ProcessState(u32) {}

RVA(0x00008b90, 0x40)
inline void CUserLogic::FinalizeStep(char*) {
    if (m_deferredCallback == NULL) {
        return;
    }
    if (m_gatedCallback != NULL && m_logicRecord->EventCode() == m_gatedCallbackCode) {
        (this->*m_gatedCallback)();
        m_gatedCallback = NULL;
    }
    (this->*m_deferredCallback)();
    m_deferredCallback = NULL;
    m_gatedCallbackCode = IDX(ACT_NONE);
}

RVA(0x00008be0, 0x1)
inline CWapX::~CWapX() {}

#endif // GRUNTZ_LOGICTYPETABLEINLINE_H
