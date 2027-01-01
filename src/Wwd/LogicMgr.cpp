#include <Wwd/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/Logic.h>
#include <DDrawMgr/LogicMgr.h>
#include <Gruntz/MapStringToOb.h>
#include <Utils/MapTyped.h>

RVA(0x00165210, 0xa2)
void CLogicMgr::Term() {
    CObject* value = NULL;
    POSITION pos = m_templatesByName.GetStartPosition();
    CString key;
    while (pos != NULL) {
        m_templatesByName.GetNextAssoc(pos, key, value);
        if (value != NULL) {
            delete static_cast<CLogic*>(value);
        }
    }
    m_templatesByName.RemoveAll();
}

RVA(0x001652c0, 0x92)
CLogic* CLogicMgr::RegisterLogicType(LogicRecordDispatchFn dispatch, const char* key, i32 flags) {
    CLogic* logic = new CLogic(GetWorld(), m_templatesByName.GetCount());
    if (!logic->Init(dispatch, flags)) {
        if (logic != NULL) {
            delete logic;
        }
        return NULL;
    }
    m_templatesByName[key] = logic;
    return logic;
}

RVA(0x00165360, 0xf1)
CString CLogicMgr::FindLogicTypeKey(CLogic* logic) {
    CObject* value = NULL;
    POSITION pos = m_templatesByName.GetStartPosition();
    CString key;
    while (pos != NULL) {
        m_templatesByName.GetNextAssoc(pos, key, value);
        if (value != NULL && static_cast<CLogic*>(value)->GetDispatch() == logic->GetDispatch()) {
            return key;
        }
    }
    CString empty;
    return empty;
}
