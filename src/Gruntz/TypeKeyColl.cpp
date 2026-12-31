#include <StdAfx.h>

#include <rva.h>

#include <ZTools/PTree.h>
#include <Enums.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/LogicEventDispatch.h>
#include <Gruntz/MovingLogicSerial.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Utils/BitArrayWord.h>
#include <ZTools/BitSet.h>
#include <ZTools/Error.h>
#include <ZTools/PTree.h>
#include <ZTools/ZVec.h>

#include <ctype.h>
#include <iostream.h>
#include <stdlib.h>
#include <string.h>

RVA(0x0016cdd0, 0x22f)
ostream& WriteCurve(ostream& accum, const CMotionState& c) {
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
    accum << c.m_reservedc0.m_x;
    accum << c.m_reservedc0.m_y;
    accum << c.m_reservedc0.m_z;
    accum << c.m_maxStep.m_x;
    accum << c.m_maxStep.m_y;
    accum << c.m_maxStep.m_z;
    accum << c.m_maxVelocity.m_x;
    accum << c.m_maxVelocity.m_y;
    accum << c.m_maxVelocity.m_z;
    return accum;
}

RVA(0x0016d000, 0x189)
istream& ReadCurve(istream& accum, CMotionState& c) {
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
    accum >> c.m_reservedc0.m_x;
    accum >> c.m_reservedc0.m_y;
    accum >> c.m_reservedc0.m_z;
    accum >> c.m_maxStep.m_x;
    accum >> c.m_maxStep.m_y;
    accum >> c.m_maxStep.m_z;
    accum >> c.m_maxVelocity.m_x;
    accum >> c.m_maxVelocity.m_y;
    accum >> c.m_maxVelocity.m_z;
    return accum;
}
