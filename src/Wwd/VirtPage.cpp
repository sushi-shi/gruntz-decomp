#include <Wwd/StdAfx.h>

#include <rva.h>

#include <Wwd/VirtPage.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/DDSurfaceCaps.h>
#include <Enums.h>
#include <Image/FileImageParse.h>
#include <RezMgr/rezmgr.h>
#include <Wap/Wap.h>
#include <Wwd/PageMgr.h>

#include <ddraw.h>
#include <stdio.h>
#include <string.h>

RVA(0x00163c90, 0x116)
b32 CVirtPage::Init(i32 w, i32 h, ColorDepth bpp, i32 flags) {
    m_flags = flags;
    if (!CPage::Init(w, h, bpp)) {
        if (m_id == IDX(DDRAW_PAGE_BACK)) {
            GetWorld()->SetInitError(WORLDERR_WORK_PAGE_INIT);
        } else {
            GetWorld()->SetInitError(WORLDERR_BACKGROUND_PAGE_INIT);
        }
        return false;
    }
    if (m_id == IDX(DDRAW_PAGE_BACK)) {
        CWap* world = GetWorld();
        m_surface = world->GetDirectDrawMgr()->WrapAttachedSurface(
            world->GetPageMgr()->GetFrontPage()->GetSurface(),
            DDSCAPS_BACKBUFFER
        );
        if (m_surface == NULL) {
            GetWorld()->SetInitError(WORLDERR_WORK_PAGE_SURFACE);
            return false;
        }
    }
    if (m_id != IDX(DDRAW_PAGE_BACK)) {
        if (HAS(m_flags, RENDER_BUFFER_SYSTEM_MEMORY)) {
            m_surface = GetWorld()
                            ->GetDirectDrawMgr()
                            ->CreateOffscreenSurface(w, h, BPP_UNSET, 0, COLORKEY_NONE);
        } else {
            m_surface = GetWorld()
                            ->GetDirectDrawMgr()
                            ->CreateKeyedSurface(w, h, BPP_UNSET, 0, COLORKEY_NONE);
        }
        if (m_surface == NULL) {
            GetWorld()->SetInitError(WORLDERR_BACKGROUND_PAGE_SURFACE);
            return false;
        }
    }
    m_ownsSurface = true;
    return true;
}

RVA(0x00163db0, 0x64)
b32 CVirtPage::Init(CDirectDrawSurface* src) {
    if (src == NULL) {
        return false;
    }
    i32 w = src->GetWidth();
    ColorDepth bpp = src->GetBitDepth();
    i32 h = src->GetHeight();
    if (!CPage::Init(w, h, bpp)) {
        return false;
    }
    m_id = IDX(DDRAW_PAGE_FOREIGN_SURFACE);
    m_surface = src;
    m_ownsSurface = false;
    return true;
}

RVA(0x00163e20, 0x2d)
void CVirtPage::Term() {
    if (m_surface != NULL && m_ownsSurface) {
        GetWorld()->GetDirectDrawMgr()->RemoveSurface(m_surface);
        m_surface = NULL;
    }
    m_width = 0;
}

RVA(0x00163e50, 0x8b)
b32 CVirtPage::LoadImage(CRezItm* src) {
    BEGIN_FILE_IMAGE_PARSE(src, format, data)
    b32 loaded =
        m_surface->LoadFromMemory(GetWorld()->GetDirectDrawMgr(), data, format, src->GetSize(), 0);
    src->UnLoad();
    return loaded;
}

RVA(0x00163ee0, 0x19)
b32 CVirtPage::LoadImageFile(char* path) {
    return m_surface->LoadFromFile(GetWorld()->GetDirectDrawMgr(), path, 0);
}

RVA(0x00163f00, 0x40)
b32 CVirtPage::RestoreIfLost() {
    if (m_surface == NULL) {
        return true;
    }
    if (!m_surface->IsLost()) {
        return true;
    }
    return m_surface->Restore() == DD_OK;
}

RVA(0x00163f40, 0x23e)
void CVirtPage::DrawBox(RECT* rect, i32 color) {
    if (rect->left < 0 || rect->left >= m_width) {
        return;
    }
    if (rect->top < 0 || rect->top >= m_height) {
        return;
    }
    if (rect->right < 0 || rect->right >= m_width) {
        return;
    }
    if (rect->bottom < 0 || rect->bottom >= m_height) {
        return;
    }

    char* bits = static_cast<char*>(m_surface->Lock(NULL));
    if (bits == NULL) {
        return;
    }
    char c = static_cast<char>(color);
    i32 n = rect->right - rect->left + 1;
    i32 i;
    if (m_bpp == BPP_RGB_16) {
        i32 offset = m_surface->PixelOffset(rect->left, rect->top);
        for (i = 0; i < n * 2; i++) {
            bits[offset + i] = c;
        }
        offset = m_surface->PixelOffset(rect->left, rect->bottom);
        for (i = 0; i < n * 2; i++) {
            bits[offset + i] = c;
        }
    } else {
        i32 offset = m_surface->PixelOffset(rect->left, rect->top);
        for (i = 0; i < n; i++) {
            bits[offset + i] = c;
        }
        offset = m_surface->PixelOffset(rect->left, rect->bottom);
        for (i = 0; i < n; i++) {
            bits[offset + i] = c;
        }
    }
    n = rect->bottom - rect->top + 1;
    for (i = 0; i < n; i++) {
        if (m_bpp == BPP_RGB_16) {
            i32 offset = m_surface->PixelOffset(rect->left, rect->top + i);
            bits[offset] = c;
            bits[offset + 1] = c;
            offset = m_surface->PixelOffset(rect->right, rect->top + i);
            bits[offset] = c;
            bits[offset + 1] = c;
        } else {
            bits[m_surface->PixelOffset(rect->left, rect->top + i)] = c;
            bits[m_surface->PixelOffset(rect->right, rect->top + i)] = c;
        }
    }

    m_surface->Unlock();
}

RVA(0x00164180, 0xcd)
void CVirtPage::DrawCross(i32 x, i32 y) {
    if (x - 4 < 0) {
        return;
    }
    if (x + 4 >= m_width) {
        return;
    }
    if (y - 4 < 0) {
        return;
    }
    if (y + 4 >= m_height) {
        return;
    }
    char* bits = static_cast<char*>(m_surface->Lock(NULL));
    if (bits == NULL) {
        return;
    }
    // Retail bug: the loops below count bytes as pixels, so on a 16-bit screen the arms of the
    // cross are half as long and of the wrong color. DrawBox tells the two depths apart.
    i32 offset = m_surface->PixelOffset(x, y);
    i32 i;
    for (i = 1; i <= 3; i++) {
        bits[offset - i] = 0;
    }
    for (i = 1; i <= 3; i++) {
        bits[offset + i] = 0;
    }
    i32 up = offset - m_surface->m_ddsd.lPitch;
    for (i = 0; i < 3; i++) {
        bits[up] = static_cast<char>(0xff);
        up -= m_surface->m_ddsd.lPitch;
    }
    i32 down = offset + m_surface->m_ddsd.lPitch;
    for (i = 0; i < 3; i++) {
        bits[down] = static_cast<char>(0xff);
        down += m_surface->m_ddsd.lPitch;
    }

    m_surface->Unlock();
}

RVA(0x00164250, 0x12b)
b32 CVirtPage::Resize(i32 w, i32 h, ColorDepth bpp) {
    if (m_width != w || m_height != h || m_bpp != bpp) {
        DWORD systemMemory;
        if (m_id == IDX(DDRAW_PAGE_OVERLAY)) {
            systemMemory = SurfaceCaps(m_surface, DDSCAPS_SYSTEMMEMORY);
        }
        GetWorld()->GetDirectDrawMgr()->RemoveSurface(m_surface);
        m_surface = NULL;
        if (m_id == IDX(DDRAW_PAGE_BACK)) {
            CWap* world = GetWorld();
            m_surface = world->GetDirectDrawMgr()->WrapAttachedSurface(
                world->GetPageMgr()->GetFrontPage()->GetSurface(),
                DDSCAPS_BACKBUFFER
            );
            if (m_surface == NULL) {
                return false;
            }
        }
        if (m_id != IDX(DDRAW_PAGE_BACK)) {
            if (systemMemory != 0) {
                m_surface = GetWorld()
                                ->GetDirectDrawMgr()
                                ->CreateOffscreenSurface(w, h, bpp, 0, COLORKEY_NONE);
            } else {
                m_surface =
                    GetWorld()->GetDirectDrawMgr()->CreateKeyedSurface(w, h, bpp, 0, COLORKEY_NONE);
            }
            if (m_surface == NULL) {
                return false;
            }
        }
        if (!CPage::Resize(w, h, bpp)) {
            return false;
        }
    }
    return true;
}

RVA(0x00164380, 0x98)
void CVirtPage::DrawCount(RECT* rc, i32 n) {
    char text[32];
    sprintf(text, "%i", n);
    DrawLabel(rc, text);
}

RVA(0x00164420, 0x79)
void CVirtPage::DrawLabel(RECT* rc, char* text) {
    CDirectDrawSurface* surface = m_surface;
    if (surface == NULL) {
        return;
    }
    HDC hdc = NULL;
    surface->GetDirectDrawSurface()->GetDC(&hdc);
    if (hdc == NULL) {
        return;
    }
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    DrawText(hdc, text, strlen(text), rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    surface->GetDirectDrawSurface()->ReleaseDC(hdc);
}
