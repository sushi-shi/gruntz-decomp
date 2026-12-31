#ifndef GRUNTZ_CGRUNTCREATIONPOINT_H
#define GRUNTZ_CGRUNTCREATIONPOINT_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CGruntCreationPoint : public CUserLogic, public CWapX {
public:
    virtual b32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE;
    RVA(0x000106e0, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_GRUNTCREATIONPOINT;
    }

public:
    CGruntCreationPoint() {}
    CGruntCreationPoint(CGameObject* obj);

    static void RegisterActs();

    virtual void FireActivation(i32 id) OVERRIDE;
    static CActReg m_stateMap;
    i32 AdvanceAnim();
};

#endif // GRUNTZ_CGRUNTCREATIONPOINT_H
