#ifndef GRUNTZ_CSPOTLIGHT_H
#define GRUNTZ_CSPOTLIGHT_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/DoubleVector.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

GZ_ENUM_CONST_BEGIN(SpotLightScore)
    SPOTLIGHT_OF_UFO = 1
GZ_ENUM_CONST_END(SpotLightScore)

GZ_ENUM_CONST_BEGIN(SpotLightDirection)
    SPOTLIGHT_COUNTERCLOCKWISE = 0,
    SPOTLIGHT_CLOCKWISE = 1
GZ_ENUM_CONST_END(SpotLightDirection)

class CSpotLight : public CUserLogic, public CWapX {
public:
    virtual b32 SerializeDispatch(CFileMemBase*, SerialMode, LogicTypeId, CGameObject*) OVERRIDE;

    RVA(0x00012ff0, 0x6)
    virtual LogicTypeId GetTypeTag() OVERRIDE {
        return LOGIC_SPOTLIGHT;
    }

public:
    CSpotLight() {}
    CSpotLight(CGameObject* obj);

    virtual void FireActivation(i32 id) OVERRIDE;

    i32 UpdateSwinging();
    i32 UpdateHolding();

    double m_orbitAngularVelocity;
    DoubleVector2 m_position;
    DoubleVector2 m_orbitCenter;
    DoubleVector2 m_orbitOffset;
    double m_orbitAngle;
    CWwdSpriteObject* m_orbitCenterObject;

    i32 m_targetPlayerIndex;
    i32 m_targetUnitIndex;
    b32 m_isQuestz;
};

#endif // GRUNTZ_CSPOTLIGHT_H
