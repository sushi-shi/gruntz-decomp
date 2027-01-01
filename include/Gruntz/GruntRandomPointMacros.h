#ifndef GRUNTZ_GRUNTRANDOMPOINTMACROS_H
#define GRUNTZ_GRUNTRANDOMPOINTMACROS_H

#define SELECT_RANDOM_EXTENT_POINT(object, outX, spanX, outY, spanY)                               \
    i32 outX = object->m_moveRect.left;                                                            \
    i32 spanX = abs(object->m_moveRect.right - outX);                                              \
    i32 outY = object->m_moveRect.top;                                                             \
    i32 spanY = abs(object->m_moveRect.bottom - outY);                                             \
    if (spanX != 0) {                                                                              \
        outX += rand() % spanX;                                                                    \
    }                                                                                              \
    if (spanY != 0) {                                                                              \
        outY += rand() % spanY;                                                                    \
    }

#define SELECT_RANDOM_EXTENT_POINT_SPANS_FIRST(object, spanX, spanY, point)                        \
    i32 spanX = abs(object->m_moveRect.right - object->m_moveRect.left);                           \
    i32 spanY = abs(object->m_moveRect.bottom - object->m_moveRect.top);                           \
    CPoint point(object->m_moveRect.left, object->m_moveRect.top);                                 \
    if (spanX != 0) {                                                                              \
        point.x += rand() % spanX;                                                                 \
    }                                                                                              \
    if (spanY != 0) {                                                                              \
        point.y += rand() % spanY;                                                                 \
    }

#define SELECT_RANDOM_EXTENT_POINT_SEPARATE_BASE(object, baseX, spanX, baseY, spanY, outX, outY)   \
    i32 baseX = object->m_moveRect.left;                                                           \
    i32 spanX = abs(object->m_moveRect.right - baseX);                                             \
    i32 baseY = object->m_moveRect.top;                                                            \
    i32 spanY = abs(object->m_moveRect.bottom - baseY);                                            \
    i32 outX = baseX;                                                                              \
    if (spanX != 0) {                                                                              \
        outX += rand() % spanX;                                                                    \
    }                                                                                              \
    i32 outY = baseY;                                                                              \
    if (spanY != 0) {                                                                              \
        outY += rand() % spanY;                                                                    \
    }

#define SELECT_RANDOM_EXTENT_POINT_UNSIGNED_CAST(object, outX, spanX, outY, spanY)                 \
    u32 outX = static_cast<u32>(object->m_moveRect.left);                                          \
    i32 spanX = abs(object->m_moveRect.right - static_cast<i32>(outX));                            \
    u32 outY = static_cast<u32>(object->m_moveRect.top);                                           \
    i32 spanY = abs(object->m_moveRect.bottom - static_cast<i32>(outY));                           \
    if (spanX != 0) {                                                                              \
        outX += rand() % spanX;                                                                    \
    }                                                                                              \
    if (spanY != 0) {                                                                              \
        outY += rand() % spanY;                                                                    \
    }

#endif // GRUNTZ_GRUNTRANDOMPOINTMACROS_H
