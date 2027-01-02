#include <Wwd/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <Enums.h>
#include <Ints.h>
#include <Wap/Dynamic.h>
#include <Wap/DynamicInline.h>
#include <Wap32/CoordUnset.h>
#include <Wwd/PageInline.h>
#include <Wwd/VirtPage.h>

#include <ddraw.h>
#include <new>

// A dot that moved less is updated with one rectangle over both places.
GZ_ENUM_CONST_BEGIN(DotMergeDistance)
    DOT_MERGE_MAX_PX = 0x20
GZ_ENUM_CONST_END(DotMergeDistance)

RVA(0x001660f0, 0xd1)
void CDotObject::Render(CVirtPage* dst) {
    if (m_clip.left == COORD_UNSET) {
        if (m_screenX < 0 || m_screenY < 0 || m_screenX >= dst->GetWidth()
            || m_screenY >= dst->GetHeight()) {
            m_dirty.Invalidate();
            return;
        }
    } else {
        if (m_screenX < m_clip.left || m_screenY < m_clip.top || m_screenX > m_clip.right
            || m_screenY > m_clip.bottom) {
            m_dirty.Invalidate();
            return;
        }
    }

    dst->GetSurface()->PutPixel(m_screenX, m_screenY, m_dotColor);
    m_dirty.m_position.x = m_screenX;
    m_dirty.m_position.y = m_screenY;
    m_dirty.m_size.cx = 1;
    m_dirty.m_size.cy = 1;
    m_dirty.Validate();
}

RVA(0x001661d0, 0xc2)
void CDotObject::BltDirty(CVirtPage* dst, CVirtPage* src) {

    m_lastDirty = m_dirty;
    if (m_lastDirty.IsValid()) {
        u8 pixel = src->GetSurface()->GetPixel(m_lastDirty.m_position.x, m_lastDirty.m_position.y);
        dst->GetSurface()->PutPixel(m_lastDirty.m_position.x, m_lastDirty.m_position.y, pixel);
        m_dirty.Invalidate();
    }
}

RVA(0x001662a0, 0x1fa)
void CDotObject::BltDirtyEx(CPage* dst, CVirtPage* src, CVirtPage* restoreSrc) {
    if (m_dirty.IsValid() && m_lastDirty.IsValid()) {
        i32 dx = abs(m_dirty.m_position.x - m_lastDirty.m_position.x) + 1;
        i32 dy = abs(m_dirty.m_position.y - m_lastDirty.m_position.y) + 1;
        if (dx > DOT_MERGE_MAX_PX || dy > DOT_MERGE_MAX_PX) {
            dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
            dst->BlitDirtyRect(src, m_lastDirty.m_position, m_lastDirty.m_size);
        } else {
            i32 left = min(m_dirty.m_position.x, m_lastDirty.m_position.x);
            i32 top = min(m_dirty.m_position.y, m_lastDirty.m_position.y);
            CPoint pos(left, top);
            CSize size(dx, dy);
            dst->BlitDirtyRect(src, pos, size);
        }
    } else if (m_dirty.IsValid()) {
        dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
    } else if (m_lastDirty.IsValid()) {
        dst->BlitDirtyRect(src, m_lastDirty.m_position, m_lastDirty.m_size);
    }
}

RVA(0x001664a0, 0x133)
void CDotObject::BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) {
    if (m_dirty.IsValid() && m_lastDirty.IsValid()) {
        const POINT& dirtyPos = m_dirty.m_position;
        const POINT& shadowPos = m_lastDirty.m_position;
        i32 dx = abs(m_dirty.m_position.x - m_lastDirty.m_position.x) + 1;
        i32 dy = abs(m_dirty.m_position.y - m_lastDirty.m_position.y) + 1;
        if (dx > DOT_MERGE_MAX_PX || dy > DOT_MERGE_MAX_PX) {
            dst->BlitDirtyRect(src, dirtyPos, m_dirty.m_size);
            dst->BlitDirtyRect(src, shadowPos, m_lastDirty.m_size);
        } else {
            i32 left = min(m_dirty.m_position.x, m_lastDirty.m_position.x);
            i32 top = min(m_dirty.m_position.y, m_lastDirty.m_position.y);
            CPoint pos(left, top);
            CSize size(dx, dy);
            dst->BlitDirtyRect(src, pos, size);
        }
    } else if (m_dirty.IsValid()) {
        dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
    } else if (m_lastDirty.IsValid()) {
        dst->BlitDirtyRect(src, m_lastDirty.m_position, m_lastDirty.m_size);
    }
}
