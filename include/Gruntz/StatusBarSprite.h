#ifndef GRUNTZ_GRUNTZ_STATUSBARSPRITE_H
#define GRUNTZ_GRUNTZ_STATUSBARSPRITE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Logic/UserLogic.h>

#define LOGIC_STATUSBARSPRITE 1023

class CStatusBarSprite : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    RVA(0x00011ac0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_STATUSBARSPRITE;
    }
    RVA(0x00011ae0, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

public:
    CStatusBarSprite() {}
    CStatusBarSprite(CDynamic* obj);
    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 Idle();
};

i32 StatusBarSprite(CDynamic*);

#endif // GRUNTZ_GRUNTZ_STATUSBARSPRITE_H
