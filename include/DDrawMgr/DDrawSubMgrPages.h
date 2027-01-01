#ifndef GRUNTZ_DDRAWMGR_CDDRAWSUBMGRPAGES_H
#define GRUNTZ_DDRAWMGR_CDDRAWSUBMGRPAGES_H

#include <rva.h>

#include <DDrawMgr/ColorDepth.h>
#include <Enums.h>
#include <Ints.h>
#include <Wap32/WapObj.h>

#include <stddef.h>

class CWap;
class CDDSurface;
class CVirtPage;
class CDDrawFrontSurface;

GZ_ENUM_BEGIN(DDrawPageKind)
    DDRAW_PAGE_FRONT = 0,
    DDRAW_PAGE_BACK = 1,
    DDRAW_PAGE_OVERLAY = 2,
    DDRAW_PAGE_FOREIGN_SURFACE = 99
GZ_ENUM_END(DDrawPageKind)

// @identity-TODO: original class spelling is unavailable; runtime class is inherited.
class CDisplayBuffers : public CWapObj {
public:
    CDisplayBuffers(CWap* owner);
    virtual ~CDisplayBuffers() OVERRIDE;

    virtual b32 IsValid() OVERRIDE;

    virtual void Unload() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;
    virtual b32 Init(i32 w, i32 h, ColorDepth bpp, i32 flags);

    CDDrawFrontSurface* GetFrontSurface() {
        return m_frontSurface;
    }

    b32 LoadPageImageFile(char* path, DDrawPageKind page);
    b32 LoadPageImage(class CRezItm* src, DDrawPageKind page);
    void BltDirtyChildrenEx();
    void FlipAndBltDirtyChildren();
    b32 RestoreLostSurfaces();
    b32 ResizePages(i32 w, i32 h, ColorDepth bpp);
    b32 CreateOverlay(b32 copyFromBack, i32 flags);
    void UnloadOverlay();
    void ClearAllPages(u32 color);
    b32 CopyFrontToSurface(CVirtPage* dst);
    b32 HasOverlay();
    b32 CopyFrontToBackBuffers();
    b32 CopyFrontToOverlay();
    b32 CopyBackToOverlay();
    b32 CopyOverlayToBack();

    CVirtPage* GetBackBuffer() const {
        return m_backBuffer;
    }
    CVirtPage* GetOverlayBuffer() const {
        return m_overlayBuffer;
    }

    CDDrawFrontSurface* m_frontSurface;
    CVirtPage* m_backBuffer;
    CVirtPage* m_overlayBuffer;
};

// @identity-TODO: CPage, the base that Claw's RTTI gives CVirtPage.
class CRenderSurface : public CWapObj {
public:
    RVA(0x00158f30, 0x27)
    CRenderSurface(CWap* owner, i32 id, i32 flags) : CWapObj(owner, id, flags) {
        Unload();
    }

    RVA(0x00158f60, 0x1d)
    virtual b32 IsValid() OVERRIDE {
        return m_width > 0 && CWapObj::IsValid();
    }
    virtual void Unload() OVERRIDE;
    RVA(0x00158f80, 0x6)
    virtual unsigned long GetType() OVERRIDE {
        return CLASSID_RENDER_SURFACE;
    }

    virtual b32 Create(i32 w, i32 h, ColorDepth bpp);
    virtual b32 Resize(i32 w, i32 h, ColorDepth bpp);

    i32 GetWidth() const {
        return m_width;
    }
    i32 GetHeight() const {
        return m_height;
    }
    CDDSurface* const& GetSurface() const {
        return m_surface;
    }

    void BlitDirtyRect(CVirtPage* other, const POINT& pos, const SIZE& size);

    virtual ~CRenderSurface() OVERRIDE;

    i32 m_width;
    i32 m_height;
    ColorDepth m_bpp;
    CRect m_srcRect;
    CDDSurface* m_surface;
};

RVA(0x00158fb0, 0x19)
inline CRenderSurface::~CRenderSurface() {
    Unload();
}

RVA(0x00158fd0, 0x41)
inline b32 CRenderSurface::Create(i32 w, i32 h, ColorDepth bpp) {
    if (w <= 0 || h <= 0) {
        return false;
    }
    m_width = w;
    m_height = h;
    m_bpp = bpp;
    m_srcRect.left = 0;
    m_srcRect.top = 0;
    m_srcRect.right = w;
    m_srcRect.bottom = h;
    return true;
}

RVA(0x00159020, 0x55)
inline b32 CRenderSurface::Resize(i32 w, i32 h, ColorDepth bpp) {
    if (w <= 0 || h <= 0) {
        return false;
    }
    if (bpp != BPP_PALETTED_8 && bpp != BPP_RGB_16 && bpp != BPP_RGB_24 && bpp != BPP_RGB_32) {
        return false;
    }
    m_width = w;
    m_height = h;
    m_bpp = bpp;
    m_srcRect.left = 0;
    m_srcRect.top = 0;
    m_srcRect.right = w;
    m_srcRect.bottom = h;
    return true;
}

RVA(0x00159080, 0x8)
inline void CRenderSurface::Unload() {
    m_width = 0;
}

class CDDrawFrontSurface : public CRenderSurface {
public:
    CDDrawFrontSurface(CWap* owner, i32 id, i32 flags) : CRenderSurface(owner, id, flags) {
        m_surface = NULL;
    }

    virtual ~CDDrawFrontSurface() OVERRIDE;

    RVA(0x00159150, 0x24)
    virtual b32 IsValid() OVERRIDE {
        return m_surface != NULL && CRenderSurface::IsValid();
    }
    virtual void Unload() OVERRIDE;
    RVA(0x00159180, 0x6)
    virtual unsigned long GetType() OVERRIDE {
        return CLASSID_FRONT_SURFACE;
    }

    virtual b32 Create(i32 w, i32 h, ColorDepth bpp) OVERRIDE;
    virtual b32 Resize(i32 w, i32 h, ColorDepth bpp) OVERRIDE;

    b32 RestoreIfLost();
};

RVA(0x001591b0, 0x19)
inline CDDrawFrontSurface::~CDDrawFrontSurface() {
    Unload();
}

RVA(0x001591d0, 0x8)
inline void CDDrawFrontSurface::Unload() {
    m_width = 0;
}

#endif // GRUNTZ_DDRAWMGR_CDDRAWSUBMGRPAGES_H
