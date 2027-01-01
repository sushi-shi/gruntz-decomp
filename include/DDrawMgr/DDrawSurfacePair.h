#ifndef GRUNTZ_CDDRAWSURFACEPAIR_H
#define GRUNTZ_CDDRAWSURFACEPAIR_H

#include <rva.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDSurface.h>
#include <Enums.h>
#include <Ints.h>
#include <Wap32/WapObj.h>

#include <stddef.h>

class CDDSurface;
class CWap;
class CRezItm;

GZ_ENUM_FLAGS_BEGIN(RenderBufferFlags, i32)
    RENDER_BUFFER_SYSTEM_MEMORY = 0x10000,
    RENDER_BUFFER_SKIP_TRANSIENT_OVERLAY_DRAW = 0x20000
GZ_ENUM_FLAGS_END(RenderBufferFlags, i32)
GZ_ENUM_FLAGS_OPS(RenderBufferFlags)

class CVirtPage : public CRenderSurface {
public:
    RVA(0x00159090, 0x24)
    virtual b32 IsValid() OVERRIDE {
        return m_surface != NULL && CRenderSurface::IsValid();
    }

    void DrawCount(RECT* rc, i32 n);
    void DrawLabel(RECT* rc, char* text);

    CVirtPage(CWap* owner, i32 id, i32 flags) : CRenderSurface(owner, id, flags) {
        m_surface = NULL;
        m_ownsSurface = true;
    }

    virtual void Unload() OVERRIDE;
    RVA(0x001590c0, 0x6)
    virtual unsigned long GetType() OVERRIDE {
        return CLASSID_RENDER_BUFFER;
    }

    virtual b32 Resize(i32 w, i32 h, ColorDepth bpp) OVERRIDE;
    virtual b32 Create(i32 w, i32 h, ColorDepth bpp, i32 flags);
    virtual b32 Create(CDDSurface* src);
    virtual b32 LoadImage(CRezItm* src);
    virtual b32 LoadImageFile(char* path);

    virtual ~CVirtPage() OVERRIDE;

    void Copy(CVirtPage* src);
    b32 RestoreIfLost();

    void DrawBox(RECT* rect, i32 color);
    void DrawCross(i32 x, i32 y);

    void BlitDirtyRect(CVirtPage* other, const POINT& pos, const SIZE& size);

    b32 m_ownsSurface;
};

RVA(0x001590f0, 0x56)
inline CVirtPage::~CVirtPage() {
    Unload();
}

inline void CopyPage(CVirtPage* dst, CVirtPage* src) {
    dst->GetSurface()->BltFast(0, 0, src->GetSurface(), &src->m_srcRect, DDBLTFAST_WAIT);
}

#endif // GRUNTZ_CDDRAWSURFACEPAIR_H
