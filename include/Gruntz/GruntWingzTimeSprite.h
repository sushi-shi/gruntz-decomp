#ifndef GRUNTZ_CGRUNTWINGZTIMESPRITE_H
#define GRUNTZ_CGRUNTWINGZTIMESPRITE_H

#include <rva.h>

#include <Gruntz/Grunt.h>
#include <Gruntz/GruntHealthSprite.h>
#include <Gruntz/LogicTypeId.h>

class CGruntWingzTimeSprite : public CGruntHealthSprite {
public:
    CGruntWingzTimeSprite() {}
    CGruntWingzTimeSprite(CDynamic* obj);

    RVA(0x000121a0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTWINGZTIMESPRITE;
    }

protected:
    virtual i32 GetValue(CGrunt* grunt) OVERRIDE;
};

#endif // GRUNTZ_CGRUNTWINGZTIMESPRITE_H
