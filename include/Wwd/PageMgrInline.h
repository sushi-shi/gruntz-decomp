#ifndef GRUNTZ_WWD_PAGEMGRINLINE_H
#define GRUNTZ_WWD_PAGEMGRINLINE_H

#include <DDrawMgr/DDSurface.h>
#include <Wwd/PageMgr.h>
#include <Wwd/VirtPage.h>

#include <stddef.h>

inline void FlipFrontAndRestoreOverlay(CPageMgr* pages) {
    pages->GetFrontPage()->GetSurface()->Flip(NULL);
    CopyPage(pages->GetBackPage(), pages->GetOverlayPage());
}

#endif // GRUNTZ_WWD_PAGEMGRINLINE_H
