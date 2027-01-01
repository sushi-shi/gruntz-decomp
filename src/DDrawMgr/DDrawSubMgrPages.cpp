#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawSubMgrPages.h>

#include <DDrawMgr/AniAdvance.h>
#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDrawPaletteRegistry.h>
#include <DDrawMgr/DDrawPlacedWorker.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDrawWorker.h>
#include <DDrawMgr/DDrawWorkerHost.h>
#include <DDrawMgr/DDrawWorkerList.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/DirectDrawMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/LogicMgr.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/SoundDevice.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/AniMgr.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/StateId.h>
#include <Image/CImage.h>
#include <Io/FileMem.h>
#include <Pix16.h>
#include <RezMgr/rezmgr.h>
#include <SafeDelete.h>
#include <Utils/MapTyped.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/Object.h>
#include <Wap32/WapObjInline.h>

#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

RVA(0x001588f0, 0x1c5)
b32 CDisplayBuffers::Init(i32 w, i32 h, ColorDepth bpp, i32 flags) {
    m_frontSurface = new CDDrawFrontSurface(m_world, IDX(DDRAW_PAGE_FRONT), 0);
    m_backBuffer = new CVirtPage(m_world, IDX(DDRAW_PAGE_BACK), 0);
    m_overlayBuffer = new CVirtPage(m_world, IDX(DDRAW_PAGE_OVERLAY), 0);

    if (!m_frontSurface->Create(w, h, bpp)) {
        GetWorld()->SetInitError(WORLDERR_FRONT_SURFACE);
        return false;
    }
    if (!m_backBuffer->Create(w, h, bpp, 0)) {
        GetWorld()->SetInitError(WORLDERR_BACK_SURFACE);
        return false;
    }
    if (!HAS(flags, SURFACEMGR_SKIP_OVERLAY)) {
        if (!m_overlayBuffer->Create(w, h, bpp, 0)) {
            GetWorld()->SetInitError(WORLDERR_OVERLAY_SURFACE);
            return false;
        }
    }
    return true;
}

RVA(0x00158ac0, 0x44)
void CDisplayBuffers::Unload() {
    SAFE_DELETE(m_frontSurface);
    SAFE_DELETE(m_backBuffer);
    SAFE_DELETE(m_overlayBuffer);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00158b10, 0x2c)
b32 CDisplayBuffers::LoadPageImageFile(char* path, DDrawPageKind page) {
    CVirtPage* target;
    if (page == DDRAW_PAGE_OVERLAY) {
        target = m_overlayBuffer;
        if (target == NULL) {
            return false;
        }
    } else {
        target = m_backBuffer;
        if (target == NULL) {
            return false;
        }
    }
    return target->LoadImageFile(path);
}

RVA(0x00158b40, 0x2c)
b32 CDisplayBuffers::LoadPageImage(CRezItm* src, DDrawPageKind page) {
    CVirtPage* target;
    if (page == DDRAW_PAGE_OVERLAY) {
        target = m_overlayBuffer;
        if (target == NULL) {
            return false;
        }
    } else {
        target = m_backBuffer;
        if (target == NULL) {
            return false;
        }
    }
    return target->LoadImage(src);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00158b70, 0x1c)
void CDisplayBuffers::BltDirtyChildrenEx() {
    GetWorld()->ChildGroup()->BltDirtyChildrenEx(m_frontSurface, m_backBuffer, m_overlayBuffer);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00158b90, 0x28)
void CDisplayBuffers::FlipAndBltDirtyChildren() {
    m_frontSurface->GetSurface()->Flip(NULL);
    CWap* world = GetWorld();
    CDynamicMgr* children = world->ChildGroup();
    CDisplayBuffers* pages = world->GetDisplayBuffers();
    children->BltDirtyChildren(pages->GetBackBuffer(), pages->GetOverlayBuffer());
}

RVA(0x00158bc0, 0x2e)
b32 CDisplayBuffers::RestoreLostSurfaces() {
    if (m_frontSurface != NULL && !m_frontSurface->RestoreIfLost()) {
        return false;
    }
    if (m_overlayBuffer != NULL && !m_overlayBuffer->RestoreIfLost()) {
        return false;
    }
    return true;
}

RVA(0x00158bf0, 0x7f)
b32 CDisplayBuffers::ResizePages(i32 w, i32 h, ColorDepth bpp) {
    if (m_frontSurface->GetWidth() != w || m_frontSurface->GetHeight() != h
        || m_frontSurface->m_bpp != bpp) {
        if (!m_frontSurface->Resize(w, h, bpp)) {
            return false;
        }
        if (!m_backBuffer->Resize(w, h, bpp)) {
            return false;
        }
        if (HasOverlay()) {
            if (!m_overlayBuffer->Resize(w, h, bpp)) {
                return false;
            }
        }
    }
    return true;
}

RVA(0x00158c70, 0x36)
b32 CDisplayBuffers::CopyFrontToSurface(CVirtPage* dst) {
    if (m_frontSurface == NULL) {
        return false;
    }
    CDDSurface* source = m_frontSurface->GetSurface();
    if (source == NULL) {
        return false;
    }
    CDDSurface* dest = dst->GetSurface();
    if (dest == NULL) {
        return false;
    }
    HRESULT hr = dest->Blt(source);
    return hr == DD_OK;
}

RVA(0x00158cb0, 0x6a)
b32 CDisplayBuffers::CreateOverlay(b32 copyFromBack, i32 flags) {
    if (m_overlayBuffer->IsValid()) {
        return false;
    }
    if (!m_overlayBuffer->Create(
            m_backBuffer->GetWidth(),
            m_backBuffer->GetHeight(),
            m_backBuffer->m_bpp,
            flags
        )) {
        return false;
    }
    if (copyFromBack) {
        CopyPage(m_overlayBuffer, m_backBuffer);
    }
    return true;
}

RVA(0x00158d20, 0x16)
b32 CDisplayBuffers::HasOverlay() {
    if (m_overlayBuffer == NULL) {
        return false;
    }
    if (!m_overlayBuffer->IsValid()) {
        return false;
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00158d40, 0xd)
void CDisplayBuffers::UnloadOverlay() {
    if (m_overlayBuffer != NULL) {
        m_overlayBuffer->Unload();
    }
}

RVA(0x00158d50, 0x61)
void CDisplayBuffers::ClearAllPages(u32 color) {
    m_backBuffer->GetSurface()->Fill(color);
    m_frontSurface->GetSurface()->Flip(NULL);
    m_backBuffer->GetSurface()->Fill(color);
    m_frontSurface->GetSurface()->Flip(NULL);
    if (HAS(GetWorld()->m_flags, SURFACEMGR_TRIPLE_BUFFER)) {
        m_backBuffer->GetSurface()->Fill(color);
        m_frontSurface->GetSurface()->Flip(NULL);
    }
}

RVA(0x00158dc0, 0x7d)
b32 CDisplayBuffers::CopyFrontToBackBuffers() {
    b32 ok = CopyFrontToSurface(m_backBuffer);
    if (ok && HAS(GetWorld()->m_flags, SURFACEMGR_TRIPLE_BUFFER)) {
        m_frontSurface->GetSurface()->Flip(NULL);
        ok = CopyFrontToSurface(m_backBuffer);
    }
    return ok;
}

RVA(0x00158e40, 0x4c)
b32 CDisplayBuffers::CopyFrontToOverlay() {
    if (!HasOverlay()) {
        return false;
    }
    return CopyFrontToSurface(m_overlayBuffer);
}

RVA(0x00158e90, 0x47)
b32 CDisplayBuffers::CopyBackToOverlay() {
    if (m_backBuffer == NULL) {
        return false;
    }
    if (m_overlayBuffer == NULL) {
        return false;
    }
    if (!m_overlayBuffer->IsValid()) {
        return false;
    }
    CopyPage(m_overlayBuffer, m_backBuffer);
    return true;
}

RVA(0x00158ee0, 0x47)
b32 CDisplayBuffers::CopyOverlayToBack() {
    if (m_backBuffer == NULL) {
        return false;
    }
    if (m_overlayBuffer == NULL) {
        return false;
    }
    if (!m_overlayBuffer->IsValid()) {
        return false;
    }
    CopyPage(m_backBuffer, m_overlayBuffer);
    return true;
}

RVA_COMPGEN(0x00158f90, 0x1e, ??_GCRenderSurface@@UAEPAXI@Z)
RVA_COMPGEN(0x001590d0, 0x1e, ??_GCVirtPage@@UAEPAXI@Z)
RVA_COMPGEN(0x00159190, 0x1e, ??_GCDDrawFrontSurface@@UAEPAXI@Z)
