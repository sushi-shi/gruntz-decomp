#ifndef GRUNTZ_GRUNTRANDOMPOINTMACROS_H
#define GRUNTZ_GRUNTRANDOMPOINTMACROS_H

#define SELECT_RANDOM_EXTENT_POINT(object, spanX, spanY, point)                                    \
    i32 spanX = abs(object->m_moveRect.right - object->m_moveRect.left);                           \
    i32 spanY = abs(object->m_moveRect.bottom - object->m_moveRect.top);                           \
    CPoint point(object->m_moveRect.left, object->m_moveRect.top);                                 \
    if (spanX != 0) {                                                                              \
        point.x += rand() % spanX;                                                                 \
    }                                                                                              \
    if (spanY != 0) {                                                                              \
        point.y += rand() % spanY;                                                                 \
    }

#endif // GRUNTZ_GRUNTRANDOMPOINTMACROS_H
