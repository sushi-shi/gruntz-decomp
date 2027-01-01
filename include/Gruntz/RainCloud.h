#ifndef GRUNTZ_CRAINCLOUD_H
#define GRUNTZ_CRAINCLOUD_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PathHazard.h>
#include <Gruntz/SerialArchive.h>

class CRainCloud : public CPathHazard {
public:
    virtual b32 SerializeDispatch(CArchiver*, SerialMode, LogicTypeId, CDynamic*) OVERRIDE;
    RVA(0x000132f0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_RAINCLOUD;
    }
    CRainCloud() {}
    CRainCloud(CDynamic* obj);

    virtual i32 Moving() OVERRIDE;
    virtual b32 HandleCollision(i32 playerIndex, i32 unitIndex) OVERRIDE;
};

#endif // GRUNTZ_CRAINCLOUD_H
