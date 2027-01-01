#ifndef GRUNTZ_TILESECRETTRIGGER_H
#define GRUNTZ_TILESECRETTRIGGER_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/TileTrigger.h>

class CTileSecretTrigger : public CTileTrigger {
public:
    RVA(0x000114f0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TILESECRETTRIGGER;
    }
    CTileSecretTrigger() {}
    CTileSecretTrigger(CDynamic* obj);
};

#endif // GRUNTZ_TILESECRETTRIGGER_H
