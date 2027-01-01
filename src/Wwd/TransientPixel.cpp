#include <Wwd/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <Wwd/TransientItems.h>
#include <Wwd/VirtPage.h>

RVA(0x00165fa0, 0x93)
void CTransientPixel::Render(CVirtPage* backBuffer, CVirtPage* overlay) {
    overlay->GetSurface()->PutPixel(m_screenX, m_screenY, m_pixelValue);
    backBuffer->GetSurface()->PutPixel(m_screenX, m_screenY, m_pixelValue);
}
