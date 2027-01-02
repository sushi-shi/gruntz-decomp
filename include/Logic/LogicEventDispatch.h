#ifndef GRUNTZ_LOGICEVENTDISPATCH_H
#define GRUNTZ_LOGICEVENTDISPATCH_H

#include <rva.h>

#include <Ints.h>

class CDynamic;
class CUserLogic;

i32 LogicHit(CDynamic*);
i32 LogicAttack(CDynamic*);
i32 LogicBump(CDynamic*);
i32 DispatchLogicEvent(CUserLogic* logic);

#endif // GRUNTZ_LOGICEVENTDISPATCH_H
