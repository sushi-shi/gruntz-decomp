#ifndef GRUNTZ_GRUNTSPRITEMACROS_H
#define GRUNTZ_GRUNTSPRITEMACROS_H

#include <Gruntz/Grunt.h>

#define LOAD_POSE(dst, sfx) ((dst) = FindAnimation("GRUNTZ_" + m_animSetName + (sfx)))

#define DEATH_FRAME()                                                                              \
    (m_wwdObject->m_animationCursor.GetAnimation()->RecordAt(0)->GetFrameParameter())

#define PICKUP(key, idv)                                                                           \
    do {                                                                                           \
        CAni* pickupAnimation = FindAnimation((key));                                              \
        m_pickupAnimation = pickupAnimation;                                                       \
        id = (idv);                                                                                \
    } while (0)

#endif // GRUNTZ_GRUNTSPRITEMACROS_H
