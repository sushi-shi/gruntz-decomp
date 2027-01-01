#ifndef GRUNTZ_CGRUNTTOYTIMESPRITE_H
#define GRUNTZ_CGRUNTTOYTIMESPRITE_H

#include <rva.h>

#include <Gruntz/Grunt.h>
#include <Gruntz/GruntHealthSprite.h>
#include <Gruntz/LogicTypeId.h>

class CGruntToyTimeSprite : public CGruntHealthSprite {
public:
    CGruntToyTimeSprite() {}
    CGruntToyTimeSprite(CDynamic* obj);

    RVA(0x000120e0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTTOYTIMESPRITE;
    }

protected:
    virtual i32 GetValue(CGrunt* grunt) OVERRIDE;
};

#endif // GRUNTZ_CGRUNTTOYTIMESPRITE_H
