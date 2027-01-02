#ifndef GRUNTZ_GRUNTZ_HAZARDCONSTANTS_H
#define GRUNTZ_GRUNTZ_HAZARDCONSTANTS_H

#include <Enums.h>

GZ_ENUM_CONST_BEGIN(StaticHazardConstants)
    HAZARD_AREA_HALF_PX = 7
GZ_ENUM_CONST_END(StaticHazardConstants)

GZ_ENUM_CONST_BEGIN(SpotLightScore)
    SPOTLIGHT_OF_UFO = 1
GZ_ENUM_CONST_END(SpotLightScore)

GZ_ENUM_CONST_BEGIN(SpotLightDirection)
    SPOTLIGHT_COUNTERCLOCKWISE = 0,
    SPOTLIGHT_CLOCKWISE = 1
GZ_ENUM_CONST_END(SpotLightDirection)

GZ_ENUM_CONST_BEGIN(KitchenSlimeDirection)
    KITCHENSLIME_CLOCKWISE = 0,
    KITCHENSLIME_COUNTERCLOCKWISE = 1
GZ_ENUM_CONST_END(KitchenSlimeDirection)

GZ_ENUM_CONST_BEGIN(PathHazardConstants)
    HAZARD_CONTACT_INSET_PX = 7
GZ_ENUM_CONST_END(PathHazardConstants)

GZ_ENUM_CONST_BEGIN(UfoConstants)
    UFO_SPOTLIGHT_COUNT = 2,
    UFO_ALPHA = 0x80
GZ_ENUM_CONST_END(UfoConstants)

GZ_ENUM_CONST_BEGIN(ExplosionScore)
    EXPLOSION_HITS_AREA = 1
GZ_ENUM_CONST_END(ExplosionScore)

// The number of a GAME_EXPLOSION animation; none given draws one.
GZ_ENUM_CONST_BEGIN(ExplosionAnimation)
    EXPLOSION_ANIM_ANY = 0
GZ_ENUM_CONST_END(ExplosionAnimation)

// The smarts of a rolling ball: its speed in the easy mode.
GZ_ENUM_CONST_BEGIN(RollingBallEasyMode)
    ROLLINGBALL_EASY_SLOWER = 0,
    ROLLINGBALL_EASY_SAME = 1
GZ_ENUM_CONST_END(RollingBallEasyMode)

#endif // GRUNTZ_GRUNTZ_HAZARDCONSTANTS_H
