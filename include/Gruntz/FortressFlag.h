#ifndef GRUNTZ_CFORTRESSFLAG_H
#define GRUNTZ_CFORTRESSFLAG_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CFortressFlag : public CUserLogic, public CWapX {
public:
    CFortressFlag() {}
    CFortressFlag(CGameObject* obj);

    static void RegisterActs();
    virtual void FireActivation(i32 id) OVERRIDE;
    static CActReg m_stateMap;
    i32 AdvanceAnim();

    RVA(0x00010e40, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_FORTRESSFLAG;
    }
    virtual b32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE;
};

#endif // GRUNTZ_CFORTRESSFLAG_H
