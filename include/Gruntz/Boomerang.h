#ifndef GRUNTZ_BOOMERANG_H
#define GRUNTZ_BOOMERANG_H

#include <rva.h>

#include <Gruntz/DoubleVector.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/Projectile.h>
#include <Gruntz/SerialArchive.h>

class CBoomerang : public CProjectile {
public:
    CBoomerang() {}
    CBoomerang(CDynamic* owner);

    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x000129b0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_BOOMERANG;
    }
    virtual void Move() OVERRIDE;
    virtual b32 Init(
        i32 weaponType,
        i32 sourcePlayerIndex,
        i32 sourceUnitIndex,
        i32 targetPxX,
        i32 targetPxY,
        i32 sourcePxX,
        i32 sourcePxY
    ) OVERRIDE;

    i32 m_launchX, m_launchY;
    DoubleVector2 m_orbitRadius;
    DoubleVector2 m_orbitCenter;
    double m_orbitAngle;
    b32 m_returning;
};
#endif // GRUNTZ_BOOMERANG_H
