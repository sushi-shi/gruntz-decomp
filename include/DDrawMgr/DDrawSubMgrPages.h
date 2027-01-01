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
    DDRAW_PAGE_BACK = 1,
    DDRAW_PAGE_OVERLAY = 2
GZ_ENUM_END(DDrawPageKind)

// @identity-TODO: original class spelling is unavailable; runtime class is inherited.
class CDisplayBuffers : public CWapObj {
public:
    CDisplayBuffers(CWap* owner);
    virtual ~CDisplayBuffers() OVERRIDE;

    virtual i32 IsValid() OVERRIDE;

    virtual void Unload() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;
    virtual i32 CreateChildren(i32 w, i32 h, ColorDepth bpp, i32 flags);

    CDDrawFrontSurface* GetFrontSurface() {
        return m_frontSurface;
    }

    i32 ResolvePageImage(char* name, DDrawPageKind pageIndex);
    i32 LoadPageImage(class CRezItm* src, DDrawPageKind pageIndex);
    void BltDirtyChildrenEx();
    void FlipAndNotify();
    i32 RestoreLostSurfaces();
    i32 ResizePages(i32 w, i32 h, ColorDepth bpp);
    i32 CreateOverlay(i32 copyFromBack, i32 createFlag);
    void UnloadOverlay();
    void ClearAllPages(u32 color);
    i32 CopyFrontToSurface(CVirtPage* dst);
    i32 HasOverlay();
    i32 CopyFrontToBackBuffers();
    i32 CopyFrontToOverlay();
    i32 CopyBackToOverlay();
    i32 CopyOverlayToBack();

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

// @identity-TODO: original class spelling is unavailable; runtime class is inherited.
class CRenderSurface : public CWapObj {
public:
    RVA(0x00158f30, 0x27)
    CRenderSurface(CWap* owner, i32 id, i32 flags) : CWapObj(owner, id, flags) {
        Unload();
    }

    RVA(0x00158f60, 0x1d)
    virtual i32 IsValid() OVERRIDE {
        if (m_width <= 0) {
            return 0;
        }
        if (m_world != NULL && m_id != WAPOBJ_ID_NONE) {
            return 1;
        }
        return 0;
    }
    virtual void Unload() OVERRIDE;
    RVA(0x00158f80, 0x6)
    virtual unsigned long GetType() OVERRIDE {
        return CLASSID_RENDER_SURFACE;
    }

    virtual i32 SetGeometry(i32 w, i32 h, ColorDepth bpp);

    virtual i32 SetGeom(i32 w, i32 h, ColorDepth bpp);

    i32 GetWidth() const {
        return m_width;
    }
    i32 GetHeight() const {
        return m_height;
    }
    CDDSurface* const& GetSurface() const {
        return m_surface;
    }

    i32 RestoreIfLost();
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
inline i32 CRenderSurface::SetGeometry(i32 w, i32 h, ColorDepth bpp) {
    if (w <= 0 || h <= 0) {
        return 0;
    }
    m_width = w;
    m_height = h;
    m_bpp = bpp;
    m_srcRect.left = 0;
    m_srcRect.top = 0;
    m_srcRect.right = w;
    m_srcRect.bottom = h;
    return 1;
}

RVA(0x00159020, 0x55)
inline i32 CRenderSurface::SetGeom(i32 w, i32 h, ColorDepth bpp) {
    if (w <= 0 || h <= 0) {
        return 0;
    }
    if (bpp != BPP_PALETTED_8 && bpp != BPP_RGB_16 && bpp != BPP_RGB_24 && bpp != BPP_RGB_32) {
        return 0;
    }
    m_width = w;
    m_height = h;
    m_bpp = bpp;
    m_srcRect.left = 0;
    m_srcRect.top = 0;
    m_srcRect.right = w;
    m_srcRect.bottom = h;
    return 1;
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
    virtual i32 IsValid() OVERRIDE {
        if (m_surface != NULL && m_width > 0 && m_world != NULL && m_id != WAPOBJ_ID_NONE) {
            return 1;
        }
        return 0;
    }
    virtual void Unload() OVERRIDE;
    RVA(0x00159180, 0x6)
    virtual unsigned long GetType() OVERRIDE {
        return CLASSID_FRONT_SURFACE;
    }

    virtual i32 SetGeometry(i32 w, i32 h, ColorDepth bpp) OVERRIDE;
    virtual i32 SetGeom(i32 w, i32 h, ColorDepth bpp) OVERRIDE;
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
