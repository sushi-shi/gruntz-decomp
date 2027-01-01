#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDSurface.h>
#include <Enums.h>

#include <ddraw.h>

// The widest mode that DirectDraw can set as a Mode X mode.
const i32 MODEX_MAX_WIDTH = 320;

RVA(0x001644a0, 0x1b0)
b32 CDDrawFrontSurface::Init(i32 w, i32 h, ColorDepth bpp) {
    CWap* world = GetWorld();
    m_width = w;
    m_height = h;
    m_bpp = bpp;
    CDirectDrawMgr* deviceManager = world->GetDeviceManager();
    i32 mode = DDSCL_FULLSCREEN | DDSCL_EXCLUSIVE;
    if (w <= MODEX_MAX_WIDTH) {
        mode |= DDSCL_ALLOWMODEX;
    }
    b32 created;
    if (HAS(world->m_flags, SURFACEMGR_EMULATION_ONLY)) {
        // API-forced: DirectDraw takes DDCREATE_EMULATIONONLY in the GUID* slot.
        GUID* emulationOnly = reinterpret_cast<GUID*>(DDCREATE_EMULATIONONLY);
        created = deviceManager->CreateDevice(world->m_hWnd, emulationOnly, w, h, bpp, mode);
    } else {
        created = deviceManager->CreateDevice(world->m_hWnd, NULL, w, h, bpp, mode);
    }
    if (!created) {
        if (deviceManager->m_lastError != DDRAWERR_NONE) {
            switch (deviceManager->m_lastError) {
                case DDRAWERR_CREATE:
                    GetWorld()->SetInitError(WORLDERR_DDRAW_CREATE);
                    break;
                case DDRAWERR_COOPERATIVE_LEVEL:
                    GetWorld()->SetInitError(WORLDERR_DDRAW_COOPERATIVE_LEVEL);
                    break;
                case DDRAWERR_CAPABILITIES:
                    GetWorld()->SetInitError(WORLDERR_DDRAW_CAPABILITIES);
                    break;
                case DDRAWERR_DISPLAY_MODE:
                    GetWorld()->SetInitError(WORLDERR_DDRAW_DISPLAY_MODE);
                    break;
                case DDRAWERR_COLOR_MASKS:
                    GetWorld()->SetInitError(WORLDERR_DDRAW_COLOR_MASKS);
                    break;
                default:
                    GetWorld()->SetInitError(WORLDERR_CREATE_DEVICE);
                    break;
            }
        } else {
            GetWorld()->SetInitError(WORLDERR_CREATE_DEVICE);
        }
        return false;
    }

    i32 backBufferCount = 1;
    if (HAS(GetWorld()->m_flags, SURFACEMGR_TRIPLE_BUFFER)) {
        backBufferCount = 2;
    }
    m_surface = deviceManager->Create24BitPrimarySurface(backBufferCount);
    if (m_surface != NULL && m_surface->IsValid()) {
        return true;
    }
    GetWorld()->SetInitError(WORLDERR_CREATE_PALETTE_SURFACE);
    return false;
}

RVA(0x00164650, 0x3)
void CVirtPage::BlitDirtyRect(CVirtPage* other, const POINT& pos, const SIZE& size) {}

RVA(0x00164660, 0x46)
b32 CDDrawFrontSurface::RestoreIfLost() {
    if (m_surface != NULL) {
        if (m_surface->IsLost()) {
            if (m_surface->Restore() != DD_OK) {
                if (m_surface->Restore() != DD_OK) {
                    return false;
                }
            }
        }
    }
    return true;
}

RVA(0x001646b0, 0xde)
b32 CDDrawFrontSurface::Resize(i32 w, i32 h, ColorDepth bpp) {
    if (m_width == w && m_height == h && m_bpp == bpp) {
        return true;
    }
    CDirectDrawMgr* manager = GetWorld()->GetDeviceManager();
    if (manager == NULL) {
        return false;
    }
    manager->RemoveSurface(m_surface);
    m_surface = NULL;
    if (manager->ConfigureSurface(w, h, bpp, 0, 0) != DD_OK) {
        return false;
    }
    i32 backBufferCount = 1;
    if (HAS(GetWorld()->m_flags, SURFACEMGR_TRIPLE_BUFFER)) {
        backBufferCount = 2;
    }
    m_surface = manager->Create24BitPrimarySurface(backBufferCount);
    if (m_surface == NULL) {
        return false;
    }
    if (!m_surface->IsValid()) {
        return false;
    }
    return CRenderSurface::Resize(w, h, bpp);
}
