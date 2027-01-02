#ifndef SRC_IMAGE_CIMAGE_H
#define SRC_IMAGE_CIMAGE_H

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/ShadeMode.h>
#include <Ints.h>
#include <Wap32/WapObj.h>

#include <stddef.h>

class CRezItm;

class CDirectDrawMgr;

class CRenderState;
class CVirtPage;

class CWap;

class CDirectDrawSurface;

class CDDrawShadeBlit;

struct CShadeTable;
struct PidHeader;

extern b32 g_imagesInSystemMemory;
extern i32 g_surfaceColorKey;

class CImage : public CWapObj {
public:
    CImage(i32 index, CWap* parent) : CWapObj(index, parent) {
        m_width = 0;
        m_height = 0;
        m_surface = NULL;
        m_shadeBlitter = NULL;
    }

    virtual ~CImage() OVERRIDE;

    RVA(0x000d5dc0, 0xb)
    virtual b32 IsValid() OVERRIDE {
        return m_width > 0;
    }

    virtual void Term() OVERRIDE;
    RVA(0x000d5de0, 0x6)
    virtual unsigned long GetType() OVERRIDE {
        return CLASSID_IMAGE;
    }

    virtual b32 CreateBlankSurface(i32 width, i32 height, b32 keyed);
    virtual b32 LoadDispatch(void* data, FileImageFormat format, u32 size, b32 keyed);
    virtual b32 Resolve(CRezItm* src, b32 keyed);
    virtual b32 Create(char* path, b32 keyed);
    virtual b32 Reload(CRezItm* src, b32 keyed);
    virtual void RenderImage(CRenderState* info, CVirtPage* dst);
    virtual void Invert(i32 unused);
    RVA(0x000d5e00, 0x3)
    virtual void Mirror(i32) {}
    RVA(0x000d5e20, 0x1b)
    virtual void Mirvert(i32 unused) {
        Invert(unused);
        Mirror(unused);
    }

    b32 BuildShadeBlitter(PidHeader* desc, u32 size);
    b32 CopyFrom(CImage* other);
    b32 SetOrigin(void* data, FileImageFormat format);
    void SetBltFastFlags(CDirectDrawSurface* surface);
    void RenderFrame(CVirtPage* target, i32 x, i32 y, i32 stateFlags);
    void RenderFrameClipped(CVirtPage* target, i32 x, i32 y, RECT* clipRect, i32 stateFlags);

    void BlitMirrorInvert(CRenderState* info, CVirtPage* dst);
    void BlitMirror(CRenderState* info, CVirtPage* dst);
    void BlitInvert(CRenderState* info, CVirtPage* dst);
    void BlitShade(CRenderState* info, CVirtPage* dst);
    void BlitShadeMirrorInvert(CRenderState* info, CVirtPage* dst);
    void BlitShadeMirror(CRenderState* info, CVirtPage* dst);
    void BlitShadeInvert(CRenderState* info, CVirtPage* dst);

    const i32& GetWidth() const {
        return m_width;
    }

    const i32& GetHeight() const {
        return m_height;
    }

    CPoint GetSize() const {
        CPoint size(GetWidth(), GetHeight());
        return size;
    }

    CDDrawShadeBlit* GetShadeBlitter() const {
        return m_shadeBlitter;
    }

    inline void SetShadeMode(ShadeMode mode);
    inline void SetShadeTable(CShadeTable* shadeTable);

    const i32& GetAnchorX() const {
        return m_anchorX;
    }

    const i32& GetAnchorY() const {
        return m_anchorY;
    }

    i32 m_width;
    i32 m_height;
    i32 m_anchorX;
    i32 m_anchorY;
    i32 m_originX;
    i32 m_originY;
    i32 m_bltFastFlags;
    CDirectDrawSurface* m_surface;
    CDDrawShadeBlit* m_shadeBlitter;
};

inline CImage::~CImage() {
    Term();
}

struct _DDBLTFX;
extern _DDBLTFX g_bltFx;
#endif // SRC_IMAGE_CIMAGE_H
