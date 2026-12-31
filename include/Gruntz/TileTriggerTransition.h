#ifndef GRUNTZ_TILETRIGGERTRANSITION_H
#define GRUNTZ_TILETRIGGERTRANSITION_H

#include <rva.h>

#include <Gruntz/LogicEventDispatch.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>
#include <Ints.h>

class CTileTriggerTransition : public CUserLogic, public CWapX {
public:
    RVA(0x00011730, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_TILETRIGGERTRANSITION;
    }

    CTileTriggerTransition() {}
    CTileTriggerTransition(CGameObject* obj);

    RVA(0x00011750, 0x47)
    virtual i32
    SerializeDispatch(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, CGameObject* object)
        OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }
    virtual void FireActivation(i32 id) OVERRIDE;
    static void RegisterActs();
    b32 Init(const char* imageSetName, const char* animationName);
    i32 UpdateTransitionAnimation();
};

#endif // GRUNTZ_TILETRIGGERTRANSITION_H
