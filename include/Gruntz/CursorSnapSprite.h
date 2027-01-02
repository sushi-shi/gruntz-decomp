#ifndef GRUNTZ_GRUNTZ_CURSORSNAPSPRITE_H
#define GRUNTZ_GRUNTZ_CURSORSNAPSPRITE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Logic/UserLogic.h>

#define LOGIC_CURSORSNAPSPRITE 1021

class CCursorSnapSprite : public CUserLogic, public CWapX {
public:
    static CActReg m_stateMap;
    static void BuildStateMap();
    RVA(0x00011860, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_CURSORSNAPSPRITE;
    }
    RVA(0x00011880, 0x47)
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    CCursorSnapSprite() {}
    CCursorSnapSprite(CDynamic* obj);

    virtual void ProcessState(u32 id) OVERRIDE;

    i32 Idle();
};

i32 CursorSnapSprite(CDynamic*);

#endif // GRUNTZ_GRUNTZ_CURSORSNAPSPRITE_H
