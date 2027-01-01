#ifndef GRUNTZ_DDRAWMGR_LOGICMGR_H
#define GRUNTZ_DDRAWMGR_LOGICMGR_H

#include <rva.h>

#include <DDrawMgr/Logic.h>
#include <Gruntz/MapStringToOb.h>
#include <Ints.h>
#include <Wap32/WapObj.h>

#include <stddef.h>

class CLogicMgr : public CWapObj {
public:
    CLogicMgr(CWap* owner);
    virtual ~CLogicMgr() OVERRIDE;

    virtual i32 IsValid() OVERRIDE;
    virtual i32 IsReady() OVERRIDE;

    virtual void Unload() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;

    virtual CLogic* RegisterLogicType(LogicRecordDispatchFn dispatch, const char* key, i32 flags);

    CLogic* FindTemplate(const char* key);

    CString FindLogicTypeKey(CLogic* record);

    CMapStringToOb m_templatesByName;
};

#endif // GRUNTZ_DDRAWMGR_LOGICMGR_H
