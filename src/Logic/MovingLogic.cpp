#include <Logic/StdAfx.h>

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MotionMacros.h>
#include <Gruntz/MotionMgr.h>
#include <Gruntz/MovingLogic.h>
#include <Gruntz/MovingLogicSerial.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/WorldMgr.h>
#include <Io/FileMem.h>
#include <Wap/Wap.h>
#include <Wwd/MoveFlags.h>

#include <math.h>
#include <stddef.h>
#include <strstrea.h>

DATA(0x001f04e8)
const u32 g_defaultMaxStep = 24;

RVA(0x0016ea90, 0x234)
void CMovingLogic::Move() {

    m_previousScreenPosition.m_x = static_cast<i32>(Motion()->m_position.m_x);
    m_previousScreenPosition.m_y = static_cast<i32>(Motion()->m_position.m_y);
    Motion()->Step(static_cast<double>(g_frameTime) * 0.001 - Motion()->m_time);

    if ((m_object->m_flags & IDX(WWD_GAME_OBJECT_FLAG_ON_CARRIER)) && m_object->m_carrier != NULL) {
        m_object->m_screenX += m_object->m_carrier->m_deltaX;
        Motion()->m_position.m_x = static_cast<double>(m_object->m_screenX);
        m_object->m_screenY += m_object->m_carrier->m_deltaY;
        Motion()->m_position.m_y = static_cast<double>(m_object->m_screenY);
    }

    if (m_object->GetMoveMode() == MOVE_GROUNDED) {
        m_collisionFlags = m_object->GetWorld()->GetLevel()->MoveToward(
            m_object,
            static_cast<i32>(Motion()->m_position.m_x),
            m_object->m_screenY,
            IDX(m_moveFlags)
        );
        Motion()->m_velocity.m_y = 0.0;
    } else {
        m_object->ClearFlags(IDX(WWD_GAME_OBJECT_FLAG_ON_CARRIER));
        m_collisionFlags = m_object->GetWorld()->GetLevel()->MoveToward(
            m_object,
            static_cast<i32>(Motion()->m_position.m_x),
            static_cast<i32>(Motion()->m_position.m_y),
            IDX(m_moveFlags)
        );
    }

    CMotionMgr* ms = Motion();
    i32 sx = m_object->m_screenX;
    if (static_cast<i32>(Motion()->m_position.m_x) != sx) {
        double d = static_cast<double>(sx);
        ms->CorrectX(d);
    }

    i32 sy = m_object->m_screenY;
    if (static_cast<i32>(Motion()->m_position.m_y) != sy) {
        double d = static_cast<double>(sy);
        ms->CorrectY(d);
    }

    if (m_object->GetMoveMode() != MOVE_DIRECT) {
        i32 f = IDX(m_collisionFlags);
        if (f & IDX(MOVE_RESULT_TILE_TOP)) {
            Motion()->m_velocity.m_y = -Motion()->m_velocity.m_y;
            return;
        }
        if (f & IDX(MOVE_RESULT_TILE_RIGHT)) {
            Motion()->m_maxBounds.m_x = static_cast<double>(m_previousScreenPosition.m_x);
            Motion()->m_velocity.m_x = Motion()->m_velocity.m_x * -0.5;
            return;
        }
        if (f & IDX(MOVE_RESULT_TILE_LEFT)) {
            Motion()->m_minBounds.m_x = static_cast<double>(m_previousScreenPosition.m_x);
            Motion()->m_velocity.m_x = Motion()->m_velocity.m_x * -0.5;
        }
    }
}

RVA(0x0016ecd0, 0x6e6)
void CMotionMgr::Step(double dt) {
    m_deltaTime = dt;
    m_time += dt;
    m_previousPosition.m_x = m_position.m_x;
    m_previousPosition.m_y = m_position.m_y;
    m_previousPosition.m_z = m_position.m_z;
    if (m_stepDisabled != false) {
        return;
    }
    STEP_AXIS(
        ArrivalVelX,
        m_velocity.m_x,
        m_acceleration.m_x,
        m_position.m_x,
        m_maxStep.m_x,
        m_minBounds.m_x,
        m_maxBounds.m_x,
        m_maxVelocity.m_x,
        m_step.m_x
    );
    STEP_AXIS(
        ArrivalVelY,
        m_velocity.m_y,
        m_acceleration.m_y,
        m_position.m_y,
        m_maxStep.m_y,
        m_minBounds.m_y,
        m_maxBounds.m_y,
        m_maxVelocity.m_y,
        m_step.m_y
    );
    STEP_AXIS(
        ArrivalVelZ,
        m_velocity.m_z,
        m_acceleration.m_z,
        m_position.m_z,
        m_maxStep.m_z,
        m_minBounds.m_z,
        m_maxBounds.m_z,
        m_maxVelocity.m_z,
        m_step.m_z
    );
}

RVA(0x0016f3c0, 0x61)
inline double CMotionMgr::ArrivalVelX(double target) {
    if (m_acceleration.m_x == 0.0) {
        return m_velocity.m_x;
    }
    double disc =
        m_velocity.m_x * m_velocity.m_x - (target - m_position.m_x) * m_acceleration.m_x * -2.0;
    disc = max(0.0, disc);
    double r = sqrt(disc);
    return (m_velocity.m_x > 0.0) ? r : -r;
}

RVA(0x0016f430, 0x61)
inline double CMotionMgr::ArrivalVelY(double target) {
    if (m_acceleration.m_y == 0.0) {
        return m_velocity.m_y;
    }
    double disc =
        m_velocity.m_y * m_velocity.m_y - (target - m_position.m_y) * m_acceleration.m_y * -2.0;
    disc = max(0.0, disc);
    double r = sqrt(disc);
    return (m_velocity.m_y > 0.0) ? r : -r;
}

inline double CMotionMgr::ArrivalVelZ(double target) {
    if (m_acceleration.m_z == 0.0) {
        return m_velocity.m_z;
    }
    double disc =
        m_velocity.m_z * m_velocity.m_z - (target - m_position.m_z) * m_acceleration.m_z * -2.0;
    disc = max(0.0, disc);
    double r = sqrt(disc);
    return (m_velocity.m_z > 0.0) ? r : -r;
}

inline void CMotionMgr::CorrectX(double position) {
    m_velocity.m_x = ArrivalVelX(position);
    double correctedStep = m_step.m_x - (m_position.m_x - position);
    m_position.m_x = position;
    m_step.m_x = correctedStep;
}

inline void CMotionMgr::CorrectY(double position) {
    m_velocity.m_y = ArrivalVelY(position);
    double correctedStep = m_step.m_y - (m_position.m_y - position);
    m_position.m_y = position;
    m_step.m_y = correctedStep;
}

RVA(0x0016f4a0, 0x1da)
i32 CMovingLogic::Archive(CArchiver* arc, i32 mode, u32 typeId, long object) {
    if (arc == NULL) {
        return 0;
    }
    switch (mode) {
        case SERIAL_LOAD: {

            i32 len;
            arc->Read(&len, sizeof(len));
            char* buf = new char[len];
            arc->Read(buf, len);
            istrstream accum(buf, len);
            ReadCurve(accum, *Motion());
            delete[] buf;
            arc->Read(&m_previousScreenPosition.m_x, sizeof(m_previousScreenPosition.m_x));
            arc->Read(&m_previousScreenPosition.m_y, sizeof(m_previousScreenPosition.m_y));
            arc->Read(&m_collisionFlags, sizeof(m_collisionFlags));
            arc->Read(&m_moveFlags, sizeof(m_moveFlags));

            break;
        }
        case SERIAL_SAVE: {

            char buf[0x100];
            ostrstream accum(buf, 0x100);
            WriteCurve(accum, *Motion());
            i32 len = accum.pcount();
            arc->Write(&len, sizeof(len));
            arc->Write(accum.str(), len);
            arc->Write(&m_previousScreenPosition.m_x, sizeof(m_previousScreenPosition.m_x));
            arc->Write(&m_previousScreenPosition.m_y, sizeof(m_previousScreenPosition.m_y));
            arc->Write(&m_collisionFlags, sizeof(m_collisionFlags));
            arc->Write(&m_moveFlags, sizeof(m_moveFlags));

            break;
        }
    }
    return CUserLogic::Archive(arc, mode, typeId, object) != 0;
}
