#ifndef GRUNTZ_DDRAWMGR_DDRAWSUBMGRPAGESINLINE_H
#define GRUNTZ_DDRAWMGR_DDRAWSUBMGRPAGESINLINE_H

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDSurface.h>

#include <stddef.h>

inline void FlipFrontAndRestoreOverlay(CDisplayBuffers* pages) {
    pages->GetFrontSurface()->GetSurface()->Flip(NULL);
    CopyPage(pages->GetBackBuffer(), pages->GetOverlayBuffer());
}

#endif // GRUNTZ_DDRAWMGR_DDRAWSUBMGRPAGESINLINE_H
