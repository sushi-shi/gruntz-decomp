#ifndef GRUNTZ_CMOVINGLOGICSERIAL_H
#define GRUNTZ_CMOVINGLOGICSERIAL_H

#include <rva.h>

#include <Gruntz/MotionMgr.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

extern const double g_movingLogicEpsilon;

class ostream;
class istream;

ostream& WriteCurve(ostream& accum, const CMotionMgr& c);
istream& ReadCurve(istream& accum, CMotionMgr& c);

#endif // GRUNTZ_CMOVINGLOGICSERIAL_H
