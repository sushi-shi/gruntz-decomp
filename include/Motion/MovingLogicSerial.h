#ifndef GRUNTZ_CMOVINGLOGICSERIAL_H
#define GRUNTZ_CMOVINGLOGICSERIAL_H

#include <Gruntz/MotionMgr.h>

extern const double g_movingLogicEpsilon;

class ostream;
class istream;

ostream& operator<<(ostream& accum, const CMotionMgr& c);
istream& operator>>(istream& accum, CMotionMgr& c);

#endif // GRUNTZ_CMOVINGLOGICSERIAL_H
