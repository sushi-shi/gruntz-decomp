#ifndef GRUNTZ_GRUNTZ_FLYINGWARPSTONE_H
#define GRUNTZ_GRUNTZ_FLYINGWARPSTONE_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/WarpStoneFragment.h>
#include <Ints.h>

class CGruntzStatusBar;
class CArchiver;

class CImage;

class CFlyingWarpStone {
public:
    CFlyingWarpStone();

    i32 Init(CGruntzStatusBar* owner, i32 srcX, i32 srcY, WarpStoneFragment fragment);
    i32 Tick(u32 dt);
    i32 Draw();

    i32 SerializeDispatch(CArchiver* ar, SerialMode mode, LogicTypeId typeId, i32 payload);

    WarpStoneFragment m_fragment;
    i32 m_targetX;
    i32 m_targetY;
    double m_currentX;
    double m_currentY;
    double m_speedPixelsPerMs;
    double m_xDirection;
    double m_yDirection;
    CImage* m_frameImage;
    CGruntzStatusBar* m_owner;
};

#endif // GRUNTZ_GRUNTZ_FLYINGWARPSTONE_H
