#include <Wwd/StdAfx.h>

#include <rva.h>

#include <Wwd/LogicMgr.h>

#include <Gruntz/MapStringToOb.h>
#include <Utils/MapTyped.h>
#include <Wwd/Logic.h>

RVA(0x00165210, 0xa2)
void CLogicMgr::Term() {
    CObject* value = NULL;
    POSITION pos = m_logicsByName.GetStartPosition();
    CString key;
    while (pos != NULL) {
        m_logicsByName.GetNextAssoc(pos, key, value);
        if (value != NULL) {
            delete static_cast<CLogic*>(value);
        }
    }
    m_logicsByName.RemoveAll();
}

RVA(0x001652c0, 0x92)
CLogic* CLogicMgr::AddLogic(LogicDispatchFn dispatch, const char* key, i32 flags) {
    CLogic* logic = new CLogic(GetWorld(), m_logicsByName.GetCount());
    if (!logic->Init(dispatch, flags)) {
        if (logic != NULL) {
            delete logic;
        }
        return NULL;
    }
    m_logicsByName[key] = logic;
    return logic;
}

RVA(0x00165360, 0xf1)
CString CLogicMgr::FindLogicKey(CLogic* logic) {
    CObject* value = NULL;
    POSITION pos = m_logicsByName.GetStartPosition();
    CString key;
    while (pos != NULL) {
        m_logicsByName.GetNextAssoc(pos, key, value);
        if (value != NULL && static_cast<CLogic*>(value)->GetDispatch() == logic->GetDispatch()) {
            return key;
        }
    }
    CString empty;
    return empty;
}
