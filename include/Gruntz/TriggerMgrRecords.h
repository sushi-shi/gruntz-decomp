#ifndef GRUNTZ_TRIGGERMGR_RECORDS_H
#define GRUNTZ_TRIGGERMGR_RECORDS_H

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <Enums.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/TraitorMode.h>
#include <Gruntz/TriggerMgr.h>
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
struct Coord;

RVA(0x00075a90, 0x27)
inline b32 IsCellPassable(i32 flags, i32 blockedMask, i32 passableMask) {
    i32 blocked = blockedMask & flags;
    if (blocked & BRICKZ_CELL_OCCUPIED) {
        return false;
    }
    if (blocked && !(passableMask & flags)) {
        return false;
    }
    return true;
}

GruntDirectionCell __stdcall FindDetourStep(
    CGrunt* grunt,
    i32 goalX,
    i32 goalY,
    i32 unusedX,
    i32 unusedY,
    GruntDirection dir,
    Coord* pCell,
    i32* pFlags
);

#endif // GRUNTZ_TRIGGERMGR_RECORDS_H
