#ifndef GRUNTZ_CGRUNTSTAMINASPRITE_H
#define GRUNTZ_CGRUNTSTAMINASPRITE_H

#include <rva.h>

#include <Gruntz/Grunt.h>
#include <Gruntz/GruntHealthSprite.h>
#include <Gruntz/LogicTypeId.h>

class CGruntStaminaSprite : public CGruntHealthSprite {
public:
    CGruntStaminaSprite() {}
    CGruntStaminaSprite(CDynamic* obj);

    RVA(0x00012020, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTSTAMINASPRITE;
    }

protected:
    virtual i32 GetValue(CGrunt* grunt) OVERRIDE;
};

#endif // GRUNTZ_CGRUNTSTAMINASPRITE_H
