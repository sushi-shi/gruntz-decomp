#ifndef GRUNTZ_DDRAWMGR_LOGICCTORINLINE_H
#define GRUNTZ_DDRAWMGR_LOGICCTORINLINE_H

#include <rva.h>

#include <DDrawMgr/Logic.h>

inline CLogic::CLogic(CWap* owner, i32 id, i32 logicFlags)
    : CWapObj(owner, id, logicFlags, CWapObj::NO_SEED) {
    ResetLogicFields();
}

#endif // GRUNTZ_DDRAWMGR_LOGICCTORINLINE_H
