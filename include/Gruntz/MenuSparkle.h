#ifndef GRUNTZ_CMENUSPARKLE_H
#define GRUNTZ_CMENUSPARKLE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CMenuSparkle : public CUserLogic, public CWapX {
public:
    virtual b32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE;
    RVA(0x00010160, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_MENUSPARKLE;
    }

public:
    CMenuSparkle() {}
    CMenuSparkle(CGameObject* obj);

    virtual void FireActivation(i32 id) OVERRIDE;
    static CActReg m_stateMap;

    i32 AdvanceAnim();
};

#endif // GRUNTZ_CMENUSPARKLE_H
