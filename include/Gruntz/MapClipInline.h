#ifndef GRUNTZ_GRUNTZ_MAPCLIPINLINE_H
#define GRUNTZ_GRUNTZ_MAPCLIPINLINE_H

#include <Gruntz/MapMgr.h>

RVA(0x0002b340, 0xaa)
inline void CMapMgr::SetClipRect(const RECT* src) {
    CRect bounds(0, 0, m_width, m_height);
    RECT clip;
    if (src != NULL) {
        clip = *src;
        clip.right++;
        clip.bottom++;
    } else {
        clip = CRect(0, 0, m_width, m_height);
    }
    RECT* dst = &m_bounds;
    if (!IntersectRect(dst, &clip, &bounds)) {
        *dst = clip;
    }
    m_gridW = dst->right - dst->left;
    m_gridH = dst->bottom - dst->top;
}

inline i32 CMapMgr::InSearchBounds(i32 x, i32 y) const {
    if (static_cast<u32>(x - m_bounds.left) >= static_cast<u32>(m_gridW)) {
        return 0;
    }
    if (static_cast<u32>(y - m_bounds.top) >= static_cast<u32>(m_gridH)) {
        return 0;
    }
    return 1;
}

#endif // GRUNTZ_GRUNTZ_MAPCLIPINLINE_H
