#ifndef GRUNTZ_DDRAWMGR_LOGICRECORDREGISTRYFINDINLINE_H
#define GRUNTZ_DDRAWMGR_LOGICRECORDREGISTRYFINDINLINE_H

#include <rva.h>

#include <DDrawMgr/LogicRecordRegistry.h>

RVA(0x0009cab0, 0x23)
inline CLogic* CLogicMgr::FindTemplate(const char* key) {
    CObject* found = NULL;
    ASSERT(key != NULL);
    m_templatesByName.Lookup(key, found);
    return static_cast<CLogic*>(found);
}

#endif // GRUNTZ_DDRAWMGR_LOGICRECORDREGISTRYFINDINLINE_H
