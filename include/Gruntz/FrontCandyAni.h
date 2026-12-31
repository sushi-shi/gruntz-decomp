#ifndef GRUNTZ_CFRONTCANDYANI_H
#define GRUNTZ_CFRONTCANDYANI_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CFrontCandyAni : public CUserLogic, public CWapX {
public:
    RVA(0x0000fdd0, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_FRONTCANDYANI;
    }
    RVA(0x0000fdf0, 0x47)
    virtual i32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    CFrontCandyAni()
        : CUserLogic(CUserLogic::INLINE_BASE) {}
    CFrontCandyAni(CGameObject* obj);

    virtual void FireActivation(i32 id) OVERRIDE;
    static CActReg m_stateMap;

    static void RegisterActs();
    i32 AdvanceAnim();
};

#endif // GRUNTZ_CFRONTCANDYANI_H
