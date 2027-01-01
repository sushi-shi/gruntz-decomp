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

// @identity-TODO: original class spelling is unavailable; runtime class is inherited.
class CVirtPage : public CRenderSurface {
public:
    RVA(0x00159090, 0x24)
    virtual i32 IsValid() OVERRIDE {
        if (m_surface != NULL && m_width > 0 && m_world != NULL && m_id != WAPOBJ_ID_NONE) {
            return 1;
        }
        return 0;
    }

    void DrawCount(RECT* rc, i32 n);
    void DrawLabel(RECT* rc, char* text);

public:
    CVirtPage(CWap* mgr, i32 kind, i32 flags) : CRenderSurface(mgr, kind, flags) {
        m_surface = NULL;
        m_ownsSurface = true;
    }

    virtual void Unload() OVERRIDE;
    RVA(0x001590c0, 0x6)
    virtual unsigned long GetType() OVERRIDE {
        return CLASSID_RENDER_BUFFER;
    }

    virtual i32 SetGeom(i32 w, i32 h, ColorDepth bpp) OVERRIDE;
    virtual i32 InitFromSurface(CDDSurface* src);
    virtual i32 Create(i32 w, i32 h, ColorDepth bpp, i32 flags);
    virtual i32 LoadImage(CRezItm* src);
    virtual i32 ResolveImageName(char* name);

    virtual ~CVirtPage() OVERRIDE;

    void CopyFrom(CVirtPage* src);
    i32 RestoreIfLost();

    void DrawBox(RECT* rect, i32 color);
    void DrawCross(i32 x, i32 y);

    void BlitDirtyRect(CVirtPage* other, const POINT& pos, const SIZE& size);

    b32 m_ownsSurface;
};

RVA(0x001590f0, 0x56)
inline CVirtPage::~CVirtPage() {
    Unload();
}

#define COPY_RENDER_BUFFER(dst, src)                                                               \
    (dst)->GetSurface()->BltFast(0, 0, (src)->GetSurface(), &(src)->m_srcRect, DDBLTFAST_WAIT)

#endif // GRUNTZ_CDDRAWSURFACEPAIR_H
