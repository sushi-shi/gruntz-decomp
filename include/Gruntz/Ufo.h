#ifndef GRUNTZ_CUFO_H
#define GRUNTZ_CUFO_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PathHazard.h>
#include <Gruntz/SerialArchive.h>

GZ_ENUM_CONST_BEGIN(UfoConstants)
    UFO_SPOTLIGHT_COUNT = 2,
    UFO_ALPHA = 0x80
GZ_ENUM_CONST_END(UfoConstants)

class CUFO : public CPathHazard {
public:
    virtual b32 SerializeDispatch(CFileMemBase*, SerialMode, LogicTypeId, CGameObject*) OVERRIDE;

    RVA(0x000133b0, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_UFO;
    }
    CUFO() {}
    CUFO(CGameObject* obj);

    virtual i32 UpdateMovement() OVERRIDE;
};

#endif // GRUNTZ_CUFO_H
