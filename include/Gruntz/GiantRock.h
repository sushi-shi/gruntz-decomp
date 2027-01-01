#ifndef GRUNTZ_GIANTROCK_H
#define GRUNTZ_GIANTROCK_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/TileTrigger.h>

class CGiantRock : public CTileTrigger {
public:
    RVA(0x000115b0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GIANTROCK;
    }
    CGiantRock() {}
    CGiantRock(CDynamic* obj);
};

#endif // GRUNTZ_GIANTROCK_H
