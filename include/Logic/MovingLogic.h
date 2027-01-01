#ifndef GRUNTZ_CMOVINGLOGIC_H
#define GRUNTZ_CMOVINGLOGIC_H

#include <rva.h>

#include <Gruntz/FrameClock.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MotionMgr.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UnsetCoord.h>
#include <Logic/UserLogic.h>
#include <Wwd/MoveFlags.h>
#include <Wwd/MoveMode.h>

#include <stddef.h>

extern const u32 g_defaultMaxStep;

class CMovingLogic : public CUserLogic {
public:
    RVA(0x00013940, 0x1e1)
    CMovingLogic() {}
    CMovingLogic(CDynamic* owner);

    virtual i32 Archive(CArchiver*, i32, u32, long) OVERRIDE;
    RVA(0x00013bb0, 0x4)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_NONE;
    }

    virtual ~CMovingLogic() OVERRIDE {}

    virtual void PostprocessState(char* name) OVERRIDE;

    virtual void Move();

    CMotionMgr* Motion() {
        return &m_motion;
    }

    CMotionMgr m_motion;
    i32 m_previousScreenX;
    i32 m_previousScreenY;
    GZ_ENUM_STORAGE(MoveResultFlags, i32) m_collisionFlags;
    GZ_ENUM_STORAGE(MoveRequestFlags, i32) m_moveFlags;
};

RVA(0x00013c70, 0x47)
inline void CMovingLogic::PostprocessState(char* name) {
    CUserLogic::PostprocessState(name);
    Move();
}

inline CMovingLogic::CMovingLogic(CDynamic* owner) : CUserLogic(owner) {
    i32 minX = m_logicRecord->GetMinX();
    if (minX == 0) {
        Motion()->m_minBounds.m_x = g_movingLogicMin;
    } else {
        Motion()->m_minBounds.m_x = static_cast<double>(minX);
    }
    i32 minY = m_logicRecord->GetMinY();
    if (minY == 0) {
        Motion()->m_minBounds.m_y = g_movingLogicMin;
    } else {
        Motion()->m_minBounds.m_y = static_cast<double>(minY);
    }
    i32 maxX = m_logicRecord->GetMaxX();
    if (maxX == 0) {
        Motion()->m_maxBounds.m_x = g_movingLogicMax;
    } else {
        Motion()->m_maxBounds.m_x = static_cast<double>(maxX);
    }
    i32 maxY = m_logicRecord->GetMaxY();
    if (maxY == 0) {
        Motion()->m_maxBounds.m_y = g_movingLogicMax;
    } else {
        Motion()->m_maxBounds.m_y = static_cast<double>(maxY);
    }
    m_motion.Init(
        static_cast<double>(m_object->m_screenX),
        static_cast<double>(m_object->m_screenY),
        0.0,
        static_cast<double>(m_object->m_speedX),
        static_cast<double>(m_object->m_speedY),
        0.0,
        0.0,
        0.0,
        0.0,
        static_cast<double>(g_frameTime) * 0.001,
        0.0
    );
    m_motion.SetMaxStep(static_cast<double>(g_defaultMaxStep));
    m_collisionFlags = 0;
    m_moveFlags = 0;
    m_object->m_moveMode = MOVE_DIRECT;
    CMovingLogic::Move();
}

#endif // GRUNTZ_CMOVINGLOGIC_H
