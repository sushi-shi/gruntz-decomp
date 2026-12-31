#ifndef GRUNTZ_CSECRETTELEPORTERTRIGGER_H
#define GRUNTZ_CSECRETTELEPORTERTRIGGER_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CSecretTeleporterTrigger : public CUserLogic, public CWapX {
public:
    RVA(0x000109f0, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_SECRETTELEPORTERTRIGGER;
    }
    RVA(0x00010a10, 0x47)
    virtual i32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    CSecretTeleporterTrigger() {}
    CSecretTeleporterTrigger(CGameObject* obj);

    static void RegisterActs();

    virtual void FireActivation(i32 id) OVERRIDE;
    static CActReg m_stateMap;

    i32 SpawnTeleporter();
};

#endif // GRUNTZ_CSECRETTELEPORTERTRIGGER_H
