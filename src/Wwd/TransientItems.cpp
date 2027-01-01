#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawPlacedWorker.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Enums.h>
#include <Image/CImage.h>

RVA(0x00165fa0, 0x93)
void CTransientPixel::Render(CVirtPage* backBuffer, CVirtPage* overlay) {
    overlay->GetSurface()->PutPixel(m_screenX, m_screenY, m_pixelValue);
    backBuffer->GetSurface()->PutPixel(m_screenX, m_screenY, m_pixelValue);
}

RVA(0x00166040, 0x66)
b32 CTransientImage::SetImageByName(const char* imageSetName, i32 frameIndex) {
    m_image = GetWorld()->FindFrame(imageSetName, frameIndex);
    return m_image != NULL;
}

RVA(0x001660b0, 0x33)
void CTransientImage::Render(CVirtPage* backBuffer, CVirtPage* overlay) {
    m_image->RenderImage(this, backBuffer);
    if (overlay->GetSurface() != NULL
        && !HAS(overlay->m_flags, RENDER_BUFFER_SKIP_TRANSIENT_OVERLAY_DRAW)) {
        m_image->RenderImage(this, overlay);
    }
}
