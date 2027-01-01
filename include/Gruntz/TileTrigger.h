#ifndef GRUNTZ_TILETRIGGER_H
#define GRUNTZ_TILETRIGGER_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/UserLogic.h>

class CTileSecretTrigger : public CTileTrigger {
public:
    RVA(0x000114f0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TILESECRETTRIGGER;
    }
    CTileSecretTrigger() {}
    CTileSecretTrigger(CDynamic* obj);
};

class CGiantRock : public CTileTrigger {
public:
    RVA(0x000115b0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GIANTROCK;
    }
    CGiantRock() {}
    CGiantRock(CDynamic* obj);
};

class CCoveredPowerup : public CTileTrigger {
public:
    RVA(0x00011670, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_COVEREDPOWERUP;
    }
    CCoveredPowerup() : CTileTrigger(CUserLogic::INLINE_BASE) {}
    CCoveredPowerup(CDynamic* obj);
};

#endif // GRUNTZ_TILETRIGGER_H
