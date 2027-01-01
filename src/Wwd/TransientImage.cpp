#include <Wwd/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <Enums.h>
#include <Image/CImage.h>
#include <Wap/Wap.h>
#include <Wap/WapFindInline.h>
#include <Wwd/TransientItems.h>
#include <Wwd/VirtPage.h>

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
