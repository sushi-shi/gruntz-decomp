#ifndef GRUNTZ_MOTIONMGR_H
#define GRUNTZ_MOTIONMGR_H

#include <rva.h>

#include <Gruntz/DoubleVector.h>
#include <Ints.h>

extern const double g_movingLogicMin;
extern const double g_movingLogicMax;

class CMotionMgr {
public:
    CMotionMgr();
    ~CMotionMgr();

    i32 Init(
        double posX,
        double posY,
        double posZ,
        double velX,
        double velY,
        double velZ,
        double accelX,
        double accelY,
        double accelZ,
        double clock,
        double dt
    );

    void SetMaxStep(double maxStep);
    void Step(double dt);
    double ArrivalVelX(double target);
    double ArrivalVelY(double target);
    double ArrivalVelZ(double target);
    void CorrectX(double position);
    void CorrectY(double position);

    double m_time;
    double m_deltaTime;
    DoubleVector3 m_acceleration;
    DoubleVector3 m_velocity;
    DoubleVector3 m_position;
    DoubleVector3 m_previousPosition;
    DoubleVector3 m_minBounds;
    DoubleVector3 m_maxBounds;
    DoubleVector3 m_step;
    b32 m_stepDisabled;
    DoubleVector3 m_reservedVector; // zeroed + save-streamed; Step never reads it
    DoubleVector3 m_maxStep;
    DoubleVector3 m_maxVelocity;
};

RVA(0x00058ba0, 0x1)
inline CMotionMgr::~CMotionMgr() {}

RVA(0x000136d0, 0x184)
inline CMotionMgr::CMotionMgr() {
    VEC3_SET(m_position, 0.0, 0.0, 0.0);
    VEC3_SET(m_velocity, 0.0, 0.0, 0.0);
    VEC3_SET(m_acceleration, 0.0, 0.0, 0.0);
    m_time = 0.0;
    m_deltaTime = 0.0;
    VEC3_SET(m_reservedVector, 0.0, 0.0, 0.0);
    m_stepDisabled = false;
    m_minBounds.m_x = g_movingLogicMin;
    m_maxBounds.m_x = g_movingLogicMax;
    m_minBounds.m_y = g_movingLogicMin;
    m_maxBounds.m_y = g_movingLogicMax;
    m_minBounds.m_z = g_movingLogicMin;
    m_maxBounds.m_z = g_movingLogicMax;
    VEC3_SET(m_maxStep, g_movingLogicMax, g_movingLogicMax, g_movingLogicMax);
    VEC3_SET(m_maxVelocity, g_movingLogicMax, g_movingLogicMax, g_movingLogicMax);
}

RVA(0x00058bc0, 0xa1)
inline i32 CMotionMgr::Init(
    double posX,
    double posY,
    double posZ,
    double velX,
    double velY,
    double velZ,
    double accelX,
    double accelY,
    double accelZ,
    double clock,
    double dt
) {
    VEC3_SET(m_position, posX, posY, posZ);
    VEC3_SET(m_velocity, velX, velY, velZ);
    VEC3_SET(m_acceleration, accelX, accelY, accelZ);
    m_time = clock;
    m_deltaTime = dt;
    return 1;
}

RVA(0x00058ca0, 0x19)
inline void CMotionMgr::SetMaxStep(double maxStep) {
    VEC3_SET(m_maxStep, maxStep, maxStep, maxStep);
}

#endif // GRUNTZ_MOTIONMGR_H
