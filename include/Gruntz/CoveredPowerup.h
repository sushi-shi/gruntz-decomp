#ifndef GRUNTZ_COVEREDPOWERUP_H
#define GRUNTZ_COVEREDPOWERUP_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/TileTrigger.h>

class CCoveredPowerup : public CTileTrigger {
public:
    RVA(0x00011670, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_COVEREDPOWERUP;
    }
    CCoveredPowerup() {}
    CCoveredPowerup(CDynamic* obj);
};

#endif // GRUNTZ_COVEREDPOWERUP_H
