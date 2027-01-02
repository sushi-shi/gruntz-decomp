#include <StdAfx.h>

#include <rva.h>

#include <Motion/MovingLogicSerial.h>

#include <iostream.h>

DATA(0x001f04b0)
const double g_movingLogicMin = -2147483647.0;
DATA(0x001f04b8)
const double g_movingLogicMax = 2147483646.0;
DATA(0x001f04c0)
const double g_movingLogicEpsilon = 0.1;

RVA(0x0016cdd0, 0x22f)
ostream& operator<<(ostream& accum, const CMotionMgr& c) {
    // Retail bug: the numbers are written as text with nothing between them, so they run together
    // and operator>> finds other ones. A moving object is given a wrong speed and place when a game
    // is loaded.
    accum << c.m_time;
    accum << c.m_deltaTime;
    accum << c.m_acceleration.m_x;
    accum << c.m_acceleration.m_y;
    accum << c.m_acceleration.m_z;
    accum << c.m_velocity.m_x;
    accum << c.m_velocity.m_y;
    accum << c.m_velocity.m_z;
    accum << c.m_position.m_x;
    accum << c.m_position.m_y;
    accum << c.m_position.m_z;
    accum << c.m_minBounds.m_x;
    accum << c.m_minBounds.m_y;
    accum << c.m_minBounds.m_z;
    accum << c.m_maxBounds.m_x;
    accum << c.m_maxBounds.m_y;
    accum << c.m_maxBounds.m_z;
    accum << c.m_step.m_x;
    accum << c.m_step.m_y;
    accum << c.m_step.m_z;
    accum << c.m_stepDisabled;
    accum << c.m_reservedVector.m_x;
    accum << c.m_reservedVector.m_y;
    accum << c.m_reservedVector.m_z;
    accum << c.m_maxStep.m_x;
    accum << c.m_maxStep.m_y;
    accum << c.m_maxStep.m_z;
    accum << c.m_maxVelocity.m_x;
    accum << c.m_maxVelocity.m_y;
    accum << c.m_maxVelocity.m_z;
    return accum;
}

RVA(0x0016d000, 0x189)
istream& operator>>(istream& accum, CMotionMgr& c) {
    accum >> c.m_time;
    accum >> c.m_deltaTime;
    accum >> c.m_acceleration.m_x;
    accum >> c.m_acceleration.m_y;
    accum >> c.m_acceleration.m_z;
    accum >> c.m_velocity.m_x;
    accum >> c.m_velocity.m_y;
    accum >> c.m_velocity.m_z;
    accum >> c.m_position.m_x;
    accum >> c.m_position.m_y;
    accum >> c.m_position.m_z;
    accum >> c.m_minBounds.m_x;
    accum >> c.m_minBounds.m_y;
    accum >> c.m_minBounds.m_z;
    accum >> c.m_maxBounds.m_x;
    accum >> c.m_maxBounds.m_y;
    accum >> c.m_maxBounds.m_z;
    accum >> c.m_step.m_x;
    accum >> c.m_step.m_y;
    accum >> c.m_step.m_z;
    accum >> c.m_stepDisabled;
    accum >> c.m_reservedVector.m_x;
    accum >> c.m_reservedVector.m_y;
    accum >> c.m_reservedVector.m_z;
    accum >> c.m_maxStep.m_x;
    accum >> c.m_maxStep.m_y;
    accum >> c.m_maxStep.m_z;
    accum >> c.m_maxVelocity.m_x;
    accum >> c.m_maxVelocity.m_y;
    accum >> c.m_maxVelocity.m_z;
    return accum;
}
