#ifndef GRUNTZ_DDRAWMGR_DRAWSUBWORKERINLINE_H
#define GRUNTZ_DDRAWMGR_DRAWSUBWORKERINLINE_H

#include <DDrawMgr/DDSurface.h>
#include <Ints.h>
#include <Wwd/PageMgr.h>
#include <Wwd/VirtPage.h>

#include <ddraw.h>
#include <stddef.h>

inline void CRenderSurface::BlitDirtyRect(CVirtPage* other, const POINT& pos, const SIZE& size) {
    CRect rc(CPoint(pos.x, pos.y), CSize(size.cx, size.cy));
    m_surface->BltEx(&rc, other->GetSurface(), &rc, DDBLT_WAIT, NULL);
}

#endif // GRUNTZ_DDRAWMGR_DRAWSUBWORKERINLINE_H
