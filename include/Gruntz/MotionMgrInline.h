#ifndef GRUNTZ_MOTIONMGRINLINE_H
#define GRUNTZ_MOTIONMGRINLINE_H

#include <Gruntz/MotionMgr.h>

#include <math.h>
#include <stdlib.h>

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

#endif // GRUNTZ_MOTIONMGRINLINE_H
