#ifndef GRUNTZ_WWD_PAGEINLINE_H
#define GRUNTZ_WWD_PAGEINLINE_H

#include <DDrawMgr/DDSurface.h>
#include <Ints.h>
#include <Wwd/PageMgr.h>
#include <Wwd/VirtPage.h>

#include <ddraw.h>
#include <stddef.h>

inline void CPage::BlitDirtyRect(CVirtPage* other, POINT pos, SIZE size) {
    CRect rc(pos.x, pos.y, pos.x + size.cx, pos.y + size.cy);
    m_surface->BltEx(&rc, other->GetSurface(), &rc, DDBLT_WAIT, NULL);
}

#endif // GRUNTZ_WWD_PAGEINLINE_H
