#ifndef GRUNTZ_GRUNTMGR_RECORDS_H
#define GRUNTZ_GRUNTMGR_RECORDS_H

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <Enums.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/TraitorMode.h>
#include <Ints.h>

enum {
    kPickupCursorIdBase = 0xc8
};

GZ_ENUM_CONST_BEGIN(GruntHitExtents)
    GRUNT_PICK_HALF_PX = 15,
    GRUNT_BODY_HALF_PX = 7
GZ_ENUM_CONST_END(GruntHitExtents)

class CGruntPuddle;
class CGrunt;

#endif // GRUNTZ_GRUNTMGR_RECORDS_H
