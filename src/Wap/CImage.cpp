#include <Wap/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDrawShadeBlit.h>
#include <DDrawMgr/DDSurface.h>
#include <Enums.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/State.h>
#include <Gruntz/WorldMgr.h>
#include <Image/CImage.h>
#include <Image/FileImageParse.h>
#include <Image/ImageClipMacros.h>
#include <RectMacros.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Wap/Wap.h>
#include <Wap32/CoordUnset.h>
#include <Wwd/PageMgr.h>
#include <Wwd/RenderState.h>
#include <Wwd/VirtPage.h>
#include <Wwd/WwdFile.h>

#include <ddraw.h>
#include <stdio.h>

DATA(0x002bf318)
DDBLTFX g_bltFx = {0};
DATA(0x002bf37c)
b32 g_imagesInSystemMemory = false;
DATA(0x002bf380)
i32 g_surfaceColorKey = 0;

static inline i32 SurfaceColorKey(b32 keyed) {
    return keyed ? g_surfaceColorKey : -1;
}

inline void CImage::SetBltFastFlags(CDirectDrawSurface* surface) {
    if (surface->m_hasColorKey) {
        m_bltFastFlags = DDBLTFAST_WAIT | DDBLTFAST_SRCCOLORKEY;
    } else {
        m_bltFastFlags = DDBLTFAST_WAIT;
    }
}

RVA(0x00152e90, 0x8b)
b32 CImage::Create(char* path, b32 keyed) {
    i32 colorKey = SurfaceColorKey(keyed);
    i32 surfaceCaps = 0;
    if (g_imagesInSystemMemory) {
        surfaceCaps = DDSCAPS_SYSTEMMEMORY;
    }

    CDirectDrawSurface* surface =
        GetWorld()->GetDirectDrawMgr()->LoadFileSurface(path, surfaceCaps, colorKey);
    m_surface = surface;
    if (surface == NULL) {
        return false;
    }

    m_width = surface->GetWidth();
    m_height = surface->GetHeight();
    m_anchorX = m_width >> 1;
    m_anchorY = m_height >> 1;
    SetBltFastFlags(surface);
    m_originX = 0;
    m_originY = 0;
    return true;
}

RVA(0x00152f20, 0x86)
b32 CImage::Resolve(CRezItm* src, b32 keyed) {
    BEGIN_FILE_IMAGE_PARSE(src, format, data)

    b32 loaded = LoadDispatch(data, format, src->GetSize(), keyed);
    src->UnLoad();
    return loaded;
}

RVA(0x00152fb0, 0x123)
b32 CImage::LoadDispatch(void* data, FileImageFormat format, u32 size, b32 keyed) {
    PidHeader* desc = static_cast<PidHeader*>(data);
    if (format != FMT_BMP && format != FMT_PCX && format != FMT_RID && format != FMT_PID) {
        return false;
    }

    if (format == FMT_PID && HAS(desc->m_flags, PID_GRAMMAR_SKIPRUN)) {
        if (!BuildShadeBlitter(desc, size)) {
            return false;
        }

        if (m_shadeBlitter != NULL && HAS(desc->m_flags, PID_SRC_8BPP_SHADE)) {
            m_shadeBlitter->Select(SHADE_DST_BY_SRC, NULL);
            return true;
        }
        return true;
    }

    i32 colorKey = SurfaceColorKey(keyed);
    if (format == FMT_PID || format == FMT_RID) {
        i32 x = desc->m_offsetX;
        i32 y = desc->m_offsetY;
        m_originX = x;
        m_originY = y;
    } else {
        m_originX = 0;
        m_originY = 0;
    }
    i32 surfaceCaps = 0;
    if (g_imagesInSystemMemory) {
        surfaceCaps = DDSCAPS_SYSTEMMEMORY;
    }

    CDirectDrawSurface* surface =
        GetWorld()
            ->GetDirectDrawMgr()
            ->LoadSurfaceFromPid(desc, format, size, surfaceCaps, colorKey);
    m_surface = surface;
    if (surface == NULL) {
        return false;
    }

    m_width = surface->GetWidth();
    m_height = surface->GetHeight();
    m_anchorX = m_width >> 1;
    m_anchorY = m_height >> 1;
    SetBltFastFlags(surface);
    return true;
}

RVA(0x001530e0, 0x92)
b32 CImage::CreateBlankSurface(i32 width, i32 height, b32 keyed) {
    i32 colorKey = SurfaceColorKey(keyed);
    i32 surfaceCaps = 0;
    if (g_imagesInSystemMemory) {
        surfaceCaps = DDSCAPS_SYSTEMMEMORY;
    }

    CDirectDrawSurface* surface =
        GetWorld()
            ->GetDirectDrawMgr()
            ->CreateKeyedSurface(width, height, BPP_UNSET, surfaceCaps, colorKey);
    m_surface = surface;
    if (surface == NULL) {
        return false;
    }

    m_width = surface->GetWidth();
    m_height = surface->GetHeight();
    m_anchorX = m_width >> 1;
    m_anchorY = m_height >> 1;
    SetBltFastFlags(surface);
    m_originX = 0;
    m_originY = 0;
    return true;
}

RVA(0x00153180, 0xda)
b32 CImage::BuildShadeBlitter(PidHeader* desc, u32 size) {
    m_shadeBlitter = new CDDrawShadeBlit();
    if (m_shadeBlitter == NULL) {
        return false;
    }

    ColorDepth depth = GetWorld()->GetPageMgr()->GetFrontPage()->m_bpp;
    if (!m_shadeBlitter->Build(desc, size, depth)) {
        return false;
    }

    i32 width = m_shadeBlitter->m_width;
    m_width = width;
    i32 height = m_shadeBlitter->m_height;
    m_height = height;
    m_bltFastFlags = DDBLTFAST_WAIT | DDBLTFAST_SRCCOLORKEY;
    m_anchorX = width >> 1;
    m_anchorY = height >> 1;
    m_originX = desc->m_offsetX;
    m_originY = desc->m_offsetY;
    return true;
}

RVA(0x00153260, 0x41)
void CImage::Term() {
    m_width = 0;
    m_height = 0;
    if (m_surface != NULL) {
        GetWorld()->GetDirectDrawMgr()->RemoveSurface(m_surface);
        m_surface = NULL;
    }
    CDDrawShadeBlit* shadeBlitter = m_shadeBlitter;
    if (shadeBlitter != NULL) {
        shadeBlitter->Teardown();
        delete shadeBlitter;
        m_shadeBlitter = NULL;
    }
}

RVA(0x001532b0, 0x80)
b32 CImage::CopyFrom(CImage* other) {
    if (other == NULL) {
        return false;
    }
    if (other->m_shadeBlitter != NULL) {
        return false;
    }
    if (m_surface == NULL) {
        return false;
    }
    if (m_shadeBlitter != NULL) {
        return false;
    }
    if (m_width != other->m_width) {
        return false;
    }
    if (m_height != other->m_height) {
        return false;
    }
    m_surface->Fill(0);
    b32 copied = m_surface->Blt(other->m_surface);
    // Retail bug: Blt answers with an HRESULT, so this is true when the copy has failed and false
    // when it was made.
    return copied != 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00153330, 0x36)
b32 CImage::SetOrigin(void* data, FileImageFormat format) {
    PidHeader* desc = static_cast<PidHeader*>(data);
    if (format == FMT_PID || format == FMT_RID) {
        i32 x = desc->m_offsetX;
        i32 y = desc->m_offsetY;
        m_originX = x;
        m_originY = y;
    } else {
        m_originX = 0;
        m_originY = 0;
    }
    return true;
}

RVA(0x00153370, 0xf)
void CImage::FlipVertical(void*) {
    if (m_surface != NULL) {
        m_surface->FlipVertical();
    }
}

RVA(0x00153380, 0xeb)
b32 CImage::Reload(CRezItm* src, b32 keyed) {
    if (m_surface == NULL) {
        return true;
    }
    if (m_surface->GetDirectDrawSurface() != NULL
        && m_surface->GetDirectDrawSurface()->IsLost() == DD_OK) {
        return true;
    }
    if (m_surface->Restore() != DD_OK) {
        Term();
        return Resolve(src, keyed);
    }

    BEGIN_FILE_IMAGE_PARSE(src, format, data)
    if (src->GetSize() == 0) {
        return false;
    }

    // Retail bug: the file that Load read in is not given back with UnLoad as Resolve does, so each
    // picture restored after the surfaces were lost keeps its file in memory.
    // Retail bug: keyed is not asked here, so a picture loaded without a transparent color gets one.
    // The other loaders go through SurfaceColorKey.
    return m_surface->LoadFromMemory(
        GetWorld()->GetDirectDrawMgr(),
        data,
        format,
        src->GetSize(),
        g_surfaceColorKey
    );
}

RVA(0x00153470, 0x31a)
void CImage::RenderImage(CRenderState* info, CVirtPage* dst) {
    SpriteStateFlags mode = info->m_stateFlags;
    if (HAS(mode, SPRITE_STATE_NO_DRAW)) {
        info->m_dirty.Invalidate();
        return;
    }
    if (HAS(mode, SPRITE_STATE_FLASH)) {
        if (g_engineFrameDelta >= info->m_flashCountdown) {
            info->m_flashCountdown = info->m_flashInterval;
            mode ^= SPRITE_STATE_FLASH_VISIBLE;
            info->m_stateFlags = mode;
        } else {
            info->m_flashCountdown -= g_engineFrameDelta;
        }
        mode = info->m_stateFlags;
        if (!HAS(mode, SPRITE_STATE_FLASH_VISIBLE)) {
            info->m_dirty.Invalidate();
            return;
        }
    }
    b32 mirror = HAS(mode, SPRITE_STATE_MIRROR);
    b32 invert = HAS(mode, SPRITE_STATE_INVERT);
    if (mirror && invert) {
        if (m_shadeBlitter) {
            BlitShadeMirrorInvert(info, dst);
        } else {
            BlitMirrorInvert(info, dst);
        }
        return;
    }
    if (mirror) {
        if (m_shadeBlitter) {
            BlitShadeMirror(info, dst);
        } else {
            BlitMirror(info, dst);
        }
        return;
    }
    if (invert) {
        if (m_shadeBlitter) {
            BlitShadeInvert(info, dst);
        } else {
            BlitInvert(info, dst);
        }
        return;
    }
    if (m_shadeBlitter) {
        BlitShade(info, dst);
        return;
    }

    LONG x = m_originX - m_anchorX + info->m_imageOffsetX + info->m_screenX;
    LONG y = m_originY - m_anchorY + info->m_imageOffsetY + info->m_screenY;
    DECLARE_IMAGE_DEST_EXTENTS(info, x, y, right, bottom);
    RECT d;
    d.left = x;
    d.top = y;
    d.right = right;
    d.bottom = bottom;
    if (info->m_flags & IDX(WWD_GAME_OBJECT_FLAG_WORLD_SPACE)) {
        CRect destClip(GetWorld()->GetLevel()->GetViewportRect());
        if (x < destClip.left) {
            d.left += destClip.left - x;
        }
        if (right > destClip.right) {
            d.right = destClip.right;
        }
        if (y < destClip.top) {
            d.top += destClip.top - y;
        }
        if (bottom > destClip.bottom) {
            d.bottom = destClip.bottom;
        }
    } else if (info->m_clip.left == COORD_UNSET) {
        if (x < 0) {
            d.left = 0;
        }
        if (right >= dst->GetWidth()) {
            d.right = dst->GetWidth() - 1;
        }
        if (y < 0) {
            d.top = 0;
        }
        if (bottom >= dst->GetHeight()) {
            d.bottom = dst->GetHeight() - 1;
        }
    } else {
        if (x < info->m_clip.left) {
            d.left = info->m_clip.left;
        }
        if (right > info->m_clip.right) {
            d.right = info->m_clip.right;
        }
        if (y < info->m_clip.top) {
            d.top = info->m_clip.top;
        }
        if (bottom > info->m_clip.bottom) {
            d.bottom = info->m_clip.bottom;
        }
    }
    i32 w = d.right - d.left + 1;
    i32 h = d.bottom - d.top + 1;
    if (w <= 0 || h <= 0) {
        info->m_dirty.Invalidate();
        return;
    }
    RECT s;
    s.left = d.left - x;
    s.top = d.top - y;
    s.right = s.left + w;
    s.bottom = s.top + h;
    dst->GetSurface()->BltFast(d.left, d.top, m_surface, &s, m_bltFastFlags);
    info->m_dirty.Set(d, w, h);
}

RVA(0x00153790, 0x6a)
void CImage::RenderFrame(CVirtPage* target, i32 x, i32 y, i32 stateFlags) {
    RVA_DYNINIT(0x00153800, 0x10, s_state)
    DATA(0x002bf2a0)
    static CRenderState s_state;
    if (s_state.Init(GetWorld(), 0, x, y, stateFlags, 0)) {
        RenderImage(&s_state, target);
    }
}

RVA(0x00153810, 0x95)
void CImage::RenderFrameClipped(CVirtPage* target, i32 x, i32 y, RECT* clipRect, i32 stateFlags) {
    RVA_DYNINIT(0x001538b0, 0x10, s_state)
    DATA(0x002bf228)
    static CRenderState s_state;
    if (s_state.Init(GetWorld(), 0, x, y, stateFlags, 0)) {
        // Retail bug: nothing clears the clip of the call before, and s_state outlives the call, so
        // a picture drawn without a clip gets the last one.
        if (clipRect != NULL) {
            s_state.m_clip = *clipRect;
        }
        RenderImage(&s_state, target);
    }
}

RVA(0x001538c0, 0x257)
void CImage::BlitMirrorInvert(CRenderState* info, CVirtPage* dst) {
    LONG x = info->m_screenX - m_originX - info->m_imageOffsetX - m_anchorX;
    LONG y = info->m_screenY - m_originY - info->m_imageOffsetY - m_anchorY;
    DECLARE_IMAGE_DEST_EXTENTS(info, x, y, right, bottom);
    DECLARE_CLIPPED_IMAGE_RECT(d, info, dst, x, y, right, bottom, w, h)
    RECT s;
    s.left = right - d.right;
    s.top = bottom - d.bottom;
    s.right = s.left + w;
    s.bottom = s.top + h;
    g_bltFx.dwDDFX = DDBLTFX_MIRRORLEFTRIGHT | DDBLTFX_MIRRORUPDOWN;
    d.right += 1;
    d.bottom += 1;
    dst->GetSurface()->BltEx(&d, m_surface, &s, DDBLT_DDFX | DDBLT_KEYSRC, &g_bltFx);
    d.right -= 1;
    d.bottom -= 1;
    info->m_dirty.Set(d, w, h);
}

RVA(0x00153b20, 0x270)
void CImage::BlitMirror(CRenderState* info, CVirtPage* dst) {
    LONG x = info->m_screenX - info->m_imageOffsetX - m_anchorX - m_originX;
    LONG y = m_originY - m_anchorY + info->m_imageOffsetY + info->m_screenY;
    DECLARE_IMAGE_DEST_EXTENTS(info, x, y, right, bottom);
    DECLARE_CLIPPED_IMAGE_RECT(d, info, dst, x, y, right, bottom, w, h)
    RECT s;
    SET_RECT_COMPONENTS(s, right - d.right, d.top - y, s.left + w, s.top + h);
    d.right += 1;
    d.bottom += 1;
    g_bltFx.dwDDFX = DDBLTFX_MIRRORLEFTRIGHT;
    dst->GetSurface()->BltEx(&d, m_surface, &s, DDBLT_DDFX | DDBLT_KEYSRC, &g_bltFx);
    d.right -= 1;
    d.bottom -= 1;
    info->m_dirty.Set(d, w, h);
}

RVA(0x00153d90, 0x259)
void CImage::BlitInvert(CRenderState* info, CVirtPage* dst) {
    LONG x = info->m_imageOffsetX - m_anchorX + m_originX + info->m_screenX;
    LONG y = info->m_screenY - m_originY - m_anchorY - info->m_imageOffsetY;
    DECLARE_IMAGE_DEST_EXTENTS(info, x, y, right, bottom);
    DECLARE_CLIPPED_IMAGE_RECT(d, info, dst, x, y, right, bottom, w, h)
    RECT s;
    SET_RECT_COMPONENTS(s, d.left - x, bottom - d.bottom, s.left + w, s.top + h);
    d.right += 1;
    d.bottom += 1;
    g_bltFx.dwDDFX = DDBLTFX_MIRRORUPDOWN;
    dst->GetSurface()->BltEx(&d, m_surface, &s, DDBLT_DDFX | DDBLT_KEYSRC, &g_bltFx);
    d.right -= 1;
    d.bottom -= 1;
    info->m_dirty.Set(d, w, h);
}

RVA(0x00153ff0, 0x280)
void CImage::BlitShade(CRenderState* info, CVirtPage* dst) {
    LONG x = info->m_screenX - m_anchorX + m_originX + info->m_imageOffsetX;
    LONG y = info->m_screenY - m_anchorY + m_originY + info->m_imageOffsetY;
    DECLARE_IMAGE_DEST_EXTENTS(info, x, y, right, bottom);
    DECLARE_CLIPPED_IMAGE_RECT(d, info, dst, x, y, right, bottom, w, h)
    RECT s;
    s.left = d.left - x;
    s.top = d.top - y;
    s.right = s.left + w - 1;
    s.bottom = s.top + h - 1;
    if (info->m_hasShadeOverride) {
        m_shadeBlitter->Select(info->GetShadeMode(), info->m_shadeTable);
        m_shadeBlitter->m_light = info->m_fillFraction;
    }
    m_shadeBlitter->Blit(&d, dst->GetSurface(), &s, false, false);
    info->m_dirty.Set(d, w, h);
}

RVA(0x00154270, 0x257)
void CImage::BlitShadeMirrorInvert(CRenderState* info, CVirtPage* dst) {
    LONG x = info->m_screenX - m_originX - m_anchorX - info->m_imageOffsetX;
    LONG y = info->m_screenY - m_originY - m_anchorY - info->m_imageOffsetY;
    DECLARE_IMAGE_DEST_EXTENTS(info, x, y, right, bottom);
    DECLARE_CLIPPED_IMAGE_RECT(d, info, dst, x, y, right, bottom, w, h)
    RECT s;
    // Retail bug: the blitter takes the clip of a mirrored picture in the order of the screen, as
    // BlitShadeMirror gives it. Counted from the right here, a picture turned both ways shows the
    // wrong half when a side is clipped.
    s.left = right - d.right;
    s.top = bottom - d.bottom;
    s.right = s.left + w - 1;
    s.bottom = s.top + h - 1;
    if (info->m_hasShadeOverride) {
        // Retail bug: m_light is not set from m_fillFraction as in BlitShade, so the picture is
        // drawn with the light of whoever drew it last.
        m_shadeBlitter->Select(info->GetShadeMode(), info->m_shadeTable);
    }
    m_shadeBlitter->Blit(&d, dst->GetSurface(), &s, true, true);
    info->m_dirty.Set(d, w, h);
}

RVA(0x001544d0, 0x275)
void CImage::BlitShadeMirror(CRenderState* info, CVirtPage* dst) {
    LONG x = info->m_screenX - m_anchorX - info->m_imageOffsetX - m_originX;
    LONG y = m_originY + info->m_imageOffsetY + info->m_screenY - m_anchorY;
    DECLARE_IMAGE_DEST_EXTENTS(info, x, y, right, bottom);
    DECLARE_CLIPPED_IMAGE_RECT(d, info, dst, x, y, right, bottom, w, h)
    RECT s;
    s.left = d.left - x;
    s.top = d.top - y;
    s.right = s.left + w - 1;
    s.bottom = s.top + h - 1;
    if (info->m_hasShadeOverride) {
        // Retail bug: m_light is not set from m_fillFraction as in BlitShade, so the picture is
        // drawn with the light of whoever drew it last.
        m_shadeBlitter->Select(info->GetShadeMode(), info->m_shadeTable);
    }
    m_shadeBlitter->Blit(&d, dst->GetSurface(), &s, true, false);
    info->m_dirty.Set(d, w, h);
}

RVA(0x00154750, 0x275)
void CImage::BlitShadeInvert(CRenderState* info, CVirtPage* dst) {
    LONG x = info->m_imageOffsetX + m_originX + info->m_screenX - m_anchorX;
    LONG y = info->m_screenY - m_originY - info->m_imageOffsetY - m_anchorY;
    DECLARE_IMAGE_DEST_EXTENTS(info, x, y, right, bottom);
    DECLARE_CLIPPED_IMAGE_RECT(d, info, dst, x, y, right, bottom, w, h)
    RECT s;
    s.left = d.left - x;
    s.top = bottom - d.bottom;
    s.right = s.left + w - 1;
    s.bottom = s.top + h - 1;
    if (info->m_hasShadeOverride) {
        // Retail bug: m_light is not set from m_fillFraction as in BlitShade, so the picture is
        // drawn with the light of whoever drew it last.
        m_shadeBlitter->Select(info->GetShadeMode(), info->m_shadeTable);
    }
    m_shadeBlitter->Blit(&d, dst->GetSurface(), &s, false, true);
    info->m_dirty.Set(d, w, h);
}

RVA_COMPGEN(0x00154a30, 0x1e, ??_GCRenderState@@UAEPAXI@Z)
