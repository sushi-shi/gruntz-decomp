#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawSurfacePair.h>

#include <DDrawMgr/AniRecord.h>
#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDrawPaletteRegistry.h>
#include <DDrawMgr/DDrawPaletteResource.h>
#include <DDrawMgr/DDrawPlacedWorker.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawWorker.h>
#include <DDrawMgr/DDrawWorkerList.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/DDSurfaceCaps.h>
#include <DDrawMgr/DirectDrawMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/Logic.h>
#include <DDrawMgr/LogicMgr.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Enums.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapStringToOb.h>
#include <Gruntz/ResolveNode.h>
#include <Gruntz/ResolveNodeInline.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/String.h>
#include <Gruntz/UserLogic.h>
#include <Image/FileImageParse.h>
#include <Image/ImageSet.h>
#include <Io/FileMem.h>
#include <Pix16.h>
#include <RectMacros.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Utils/MapTyped.h>
#include <Wwd/WwdObjMgrInline.h>

#include <ddraw.h>
#include <stdio.h>
#include <string.h>

RVA(0x00163bc0, 0x2c)
void CTransientDrawList::Unload() {
    Clear();
}

RVA(0x00163bf0, 0x6d)
void CTransientDrawList::RenderAndPrune(CVirtPage* backBuffer, CVirtPage* overlay) {
    POSITION pos = m_items.GetHeadPosition();
    while (pos != NULL) {
        POSITION current = pos;
        CTransientDrawItem* child = static_cast<CTransientDrawItem*>(m_items.GetNext(pos));
        child->Render(backBuffer, overlay);
        child->m_renderPassesRemaining--;
        if ((overlay->GetSurface() != NULL
             && !HAS(overlay->m_flags, RENDER_BUFFER_SKIP_TRANSIENT_OVERLAY_DRAW))
            || child->m_renderPassesRemaining <= 0) {
            m_items.RemoveAt(current);
            if (child != NULL) {
                delete child;
            }
        }
    }
}

RVA(0x00163c60, 0x2c)
void CTransientDrawList::Clear() {
    POSITION pos = m_items.GetHeadPosition();
    while (pos != NULL) {
        CTransientDrawItem* child = static_cast<CTransientDrawItem*>(m_items.GetNext(pos));
        if (child != NULL) {
            delete child;
        }
    }
    m_items.RemoveAll();
}

RVA(0x00163c90, 0x116)
b32 CVirtPage::Create(i32 w, i32 h, ColorDepth bpp, i32 flags) {
    m_flags = flags;
    if (!CRenderSurface::Create(w, h, bpp)) {
        if (m_id == IDX(DDRAW_PAGE_BACK)) {
            GetWorld()->SetInitError(WORLDERR_FRONT_DIMENSIONS);
        } else {
            GetWorld()->SetInitError(WORLDERR_BACK_DIMENSIONS);
        }
        return false;
    }
    if (m_id == IDX(DDRAW_PAGE_BACK)) {
        CWap* world = GetWorld();
        m_surface = world->GetDeviceManager()->WrapAttachedSurface(
            world->GetDisplayBuffers()->GetFrontSurface()->GetSurface(),
            DDSCAPS_BACKBUFFER
        );
        if (m_surface == NULL) {
            GetWorld()->SetInitError(WORLDERR_FRONT_SURFACE_COPY);
            return false;
        }
    }
    if (m_id != IDX(DDRAW_PAGE_BACK)) {
        if (HAS(m_flags, RENDER_BUFFER_SYSTEM_MEMORY)) {
            m_surface =
                GetWorld()->GetDeviceManager()->CreateOffscreenSurface(w, h, BPP_UNSET, 0, -1);
        } else {
            m_surface = GetWorld()->GetDeviceManager()->CreateKeyedSurface(w, h, BPP_UNSET, 0, -1);
        }
        if (m_surface == NULL) {
            GetWorld()->SetInitError(WORLDERR_BACK_SURFACE_CREATE);
            return false;
        }
    }
    m_ownsSurface = true;
    return true;
}

RVA(0x00163db0, 0x64)
b32 CVirtPage::Create(CDDSurface* src) {
    if (src == NULL) {
        return false;
    }
    i32 w = src->GetWidth();
    ColorDepth bpp = src->GetBitDepth();
    i32 h = src->GetHeight();
    if (!CRenderSurface::Create(w, h, bpp)) {
        return false;
    }
    m_id = IDX(DDRAW_PAGE_FOREIGN_SURFACE);
    m_surface = src;
    m_ownsSurface = false;
    return true;
}

RVA(0x00163e20, 0x2d)
void CVirtPage::Unload() {
    if (m_surface != NULL && m_ownsSurface) {
        GetWorld()->GetDeviceManager()->RemoveSurface(m_surface);
        m_surface = NULL;
    }
    m_width = 0;
}

RVA(0x00163e50, 0x8b)
b32 CVirtPage::LoadImage(CRezItm* src) {
    BEGIN_FILE_IMAGE_PARSE(src, format, data)
    b32 loaded =
        m_surface->Resolve(GetWorld()->GetDeviceManager(), data, format, src->GetSize(), 0);
    src->UnLoad();
    return loaded;
}

RVA(0x00163ee0, 0x19)
b32 CVirtPage::LoadImageFile(char* path) {
    return m_surface->MakeImageKey(GetWorld()->GetDeviceManager(), path, 0);
}

static inline b32 IsSurfaceLost(CDDSurface* surface) {
    return surface->m_ddSurface == NULL || surface->m_ddSurface->IsLost() != DD_OK;
}

static inline HRESULT RestoreSurface(CDDSurface* surface) {
    return surface->m_ddSurface->Restore();
}

RVA(0x00163f00, 0x40)
b32 CVirtPage::RestoreIfLost() {
    if (m_surface == NULL) {
        return true;
    }
    if (!IsSurfaceLost(m_surface)) {
        return true;
    }
    return RestoreSurface(m_surface) == DD_OK;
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
    i32 offset = m_surface->PixelOffset(x, y);
    i32 i;
    for (i = 1; i <= 3; i++) {
        bits[offset - i] = 0;
    }
    for (i = 1; i <= 3; i++) {
        bits[offset + i] = 0;
    }
    i32 up = offset - m_surface->m_apiDesc.lPitch;
    for (i = 0; i < 3; i++) {
        bits[up] = static_cast<char>(0xff);
        up -= m_surface->m_apiDesc.lPitch;
    }
    i32 down = offset + m_surface->m_apiDesc.lPitch;
    for (i = 0; i < 3; i++) {
        bits[down] = static_cast<char>(0xff);
        down += m_surface->m_apiDesc.lPitch;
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
        GetWorld()->GetDeviceManager()->RemoveSurface(m_surface);
        m_surface = NULL;
        if (m_id == IDX(DDRAW_PAGE_BACK)) {
            CWap* world = GetWorld();
            m_surface = world->GetDeviceManager()->WrapAttachedSurface(
                world->GetDisplayBuffers()->GetFrontSurface()->GetSurface(),
                DDSCAPS_BACKBUFFER
            );
            if (m_surface == NULL) {
                return false;
            }
        }
        if (m_id != IDX(DDRAW_PAGE_BACK)) {
            if (systemMemory != 0) {
                m_surface =
                    GetWorld()->GetDeviceManager()->CreateOffscreenSurface(w, h, bpp, 0, -1);
            } else {
                m_surface = GetWorld()->GetDeviceManager()->CreateKeyedSurface(w, h, bpp, 0, -1);
            }
            if (m_surface == NULL) {
                return false;
            }
        }
        if (!CRenderSurface::Resize(w, h, bpp)) {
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
    CDDSurface* surface = m_surface;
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

// The widest mode that DirectDraw can set as a Mode X mode.
const i32 MODEX_MAX_WIDTH = 320;

RVA(0x001644a0, 0x1b0)
b32 CDDrawFrontSurface::Create(i32 w, i32 h, ColorDepth bpp) {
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
        if (IsSurfaceLost(m_surface)) {
            if (RestoreSurface(m_surface) != DD_OK) {
                if (RestoreSurface(m_surface) != DD_OK) {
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

const i32 DEFAULT_FLASH_INTERVAL_MS = 50;

RVA(0x00164790, 0x41)
b32 CRenderState::SetPosition(i32 x, i32 y) {
    m_screenX = x;
    m_imageOffsetX = 0;
    m_imageOffsetY = 0;
    m_stateFlags = SPRITE_STATE_NONE;
    m_flashCountdown = 0;
    m_screenY = y;
    m_flashInterval = DEFAULT_FLASH_INTERVAL_MS;
    ResetDrawFill();
    m_level = GetWorld()->GetLevel();
    return true;
}

RVA(0x001647e0, 0x48)
b32 CRenderState::Init(
    CWap* owner,
    i32 id,
    i32 resolveX,
    i32 resolveY,
    GZ_ENUM_PARAM(SpriteStateFlags, i32) stateFlags,
    i32 flags
) {
    m_world = owner;
    m_id = id;
    m_flags = flags;
    ResetDrawFill();
    SetPosition(resolveX, resolveY);
    m_stateFlags = stateFlags;
    return true;
}

RVA(0x00164830, 0xec)
b32 CLogic::Archive(CArchiver* archive, i32 mode, u32 typeId, long object) {
    if (archive == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_PRESAVE:
            if (!CacheTargetId(archive)) {
                return false;
            }
            break;
        case SERIAL_SAVE:
            if (!Save(archive)) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (!Load(archive)) {
                return false;
            }
            break;
        case SERIAL_POSTLOAD:
            if (!ResolveTarget(archive)) {
                return false;
            }
            break;
    }
    if (m_userLogic != NULL) {
        if (!m_userLogic->Archive(archive, mode, typeId, object)) {
            return false;
        }
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00164920, 0x35)
b32 CLogic::CacheTargetId(void* context) {
    if (context == NULL) {
        return false;
    }
    m_targetId = 0;
    if (m_target != NULL) {
        m_targetId = m_target->GetObjectId();
    }
    return true;
}

RVA(0x00164960, 0x41a)
b32 CLogic::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Write(&m_eventCode, sizeof(m_eventCode));
    ar->Write(&m_timeDelay, sizeof(m_timeDelay));
    ar->Write(&m_frameDelay, sizeof(m_frameDelay));
    ar->Write(&m_userFlags, sizeof(m_userFlags));
    ar->Write(&m_minX, sizeof(m_minX));
    ar->Write(&m_maxX, sizeof(m_maxX));
    ar->Write(&m_minY, sizeof(m_minY));
    ar->Write(&m_maxY, sizeof(m_maxY));
    ar->Write(&m_pad3c, sizeof(m_pad3c));
    ar->Write(&m_reserved40, sizeof(m_reserved40));
    ar->Write(&m_tweakX, sizeof(m_tweakX));
    ar->Write(&m_tweakY, sizeof(m_tweakY));
    ar->Write(&m_scrollTargetX, sizeof(m_scrollTargetX));
    ar->Write(&m_scrollTargetY, sizeof(m_scrollTargetY));
    ar->Write(&m_pad54, sizeof(m_pad54));
    ar->Write(&m_reserved58, sizeof(m_reserved58));
    ar->Write(&m_reserved5c, sizeof(m_reserved5c));
    ar->Write(&m_reserved60, sizeof(m_reserved60));
    ar->Write(&m_user1, sizeof(m_user1));
    ar->Write(&m_user2, sizeof(m_user2));
    ar->Write(&m_user3, sizeof(m_user3));
    ar->Write(&m_user4, sizeof(m_user4));
    ar->Write(&m_user5, sizeof(m_user5));
    ar->Write(&m_user6, sizeof(m_user6));
    ar->Write(&m_user7, sizeof(m_user7));
    ar->Write(&m_user8, sizeof(m_user8));
    ar->Write(&m_reserved84, sizeof(m_reserved84));
    ar->Write(&m_reserved88, sizeof(m_reserved88));
    ar->Write(&m_reserved8c, sizeof(m_reserved8c));
    ar->Write(&m_reserved90, sizeof(m_reserved90));
    ar->Write(&m_reserved94, sizeof(m_reserved94));
    ar->Write(&m_reserved98, sizeof(m_reserved98));
    ar->Write(&m_reserved9c, sizeof(m_reserved9c));
    ar->Write(&m_reserveda0, sizeof(m_reserveda0));
    ar->Write(&m_reserveda4, sizeof(m_reserveda4));
    ar->Write(&m_reserveda8, sizeof(m_reserveda8));
    ar->Write(&m_reservedac, sizeof(m_reservedac));
    ar->Write(&m_reservedb0, sizeof(m_reservedb0));
    ar->Write(&m_reservedb4, sizeof(m_reservedb4));
    ar->Write(&m_counter, sizeof(m_counter));
    ar->Write(&m_speed, sizeof(m_speed));
    ar->Write(&m_padc0, sizeof(m_padc0));
    ar->Write(&m_reservedc4, sizeof(m_reservedc4));
    ar->Write(&m_width, sizeof(m_width));
    ar->Write(&m_height, sizeof(m_height));
    ar->Write(&m_reservedd0, sizeof(m_reservedd0));
    ar->Write(&m_reservede0, sizeof(m_reservede0));
    ar->Write(&m_userRect1, sizeof(m_userRect1));
    ar->Write(&m_userRect2, sizeof(m_userRect2));
    ar->Write(&m_pad110, sizeof(m_pad110));
    ar->Write(&m_reserved120, sizeof(m_reserved120));
    ar->Write(&m_sparkleDelay, sizeof(m_sparkleDelay));
    ar->Write(&m_pad134, sizeof(m_pad134));
    ar->Write(&m_reserved138, sizeof(m_reserved138));
    ar->Write(&m_reserved13c, sizeof(m_reserved13c));
    ar->Write(&m_reserved140, sizeof(m_reserved140));
    ar->Write(&m_reserved144, sizeof(m_reserved144));
    ar->Write(&m_reserved148, sizeof(m_reserved148));
    ar->Write(&m_reserved14c, sizeof(m_reserved14c));
    ar->Write(&m_reserved150, sizeof(m_reserved150));
    ar->Write(&m_reserved154, sizeof(m_reserved154));
    ar->Write(&m_reserved158, sizeof(m_reserved158));
    ar->Write(&m_reserved15c, sizeof(m_reserved15c));
    ar->Write(&m_reserved160, sizeof(m_reserved160));
    ar->Write(&m_reserved164, sizeof(m_reserved164));
    ar->Write(&m_targetId, sizeof(m_targetId));
    ar->Write(&m_payloadSize, sizeof(m_payloadSize));
    if (m_payload != NULL && m_payloadSize > 0) {
        ar->Write(m_payload, m_payloadSize);
    }
    return true;
}

RVA(0x00164d80, 0x421)
b32 CLogic::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Read(&m_eventCode, sizeof(m_eventCode));
    ar->Read(&m_timeDelay, sizeof(m_timeDelay));
    ar->Read(&m_frameDelay, sizeof(m_frameDelay));
    ar->Read(&m_userFlags, sizeof(m_userFlags));
    ar->Read(&m_minX, sizeof(m_minX));
    ar->Read(&m_maxX, sizeof(m_maxX));
    ar->Read(&m_minY, sizeof(m_minY));
    ar->Read(&m_maxY, sizeof(m_maxY));
    ar->Read(&m_pad3c, sizeof(m_pad3c));
    ar->Read(&m_reserved40, sizeof(m_reserved40));
    ar->Read(&m_tweakX, sizeof(m_tweakX));
    ar->Read(&m_tweakY, sizeof(m_tweakY));
    ar->Read(&m_scrollTargetX, sizeof(m_scrollTargetX));
    ar->Read(&m_scrollTargetY, sizeof(m_scrollTargetY));
    ar->Read(&m_pad54, sizeof(m_pad54));
    ar->Read(&m_reserved58, sizeof(m_reserved58));
    ar->Read(&m_reserved5c, sizeof(m_reserved5c));
    ar->Read(&m_reserved60, sizeof(m_reserved60));
    ar->Read(&m_user1, sizeof(m_user1));
    ar->Read(&m_user2, sizeof(m_user2));
    ar->Read(&m_user3, sizeof(m_user3));
    ar->Read(&m_user4, sizeof(m_user4));
    ar->Read(&m_user5, sizeof(m_user5));
    ar->Read(&m_user6, sizeof(m_user6));
    ar->Read(&m_user7, sizeof(m_user7));
    ar->Read(&m_user8, sizeof(m_user8));
    ar->Read(&m_reserved84, sizeof(m_reserved84));
    ar->Read(&m_reserved88, sizeof(m_reserved88));
    ar->Read(&m_reserved8c, sizeof(m_reserved8c));
    ar->Read(&m_reserved90, sizeof(m_reserved90));
    ar->Read(&m_reserved94, sizeof(m_reserved94));
    ar->Read(&m_reserved98, sizeof(m_reserved98));
    ar->Read(&m_reserved9c, sizeof(m_reserved9c));
    ar->Read(&m_reserveda0, sizeof(m_reserveda0));
    ar->Read(&m_reserveda4, sizeof(m_reserveda4));
    ar->Read(&m_reserveda8, sizeof(m_reserveda8));
    ar->Read(&m_reservedac, sizeof(m_reservedac));
    ar->Read(&m_reservedb0, sizeof(m_reservedb0));
    ar->Read(&m_reservedb4, sizeof(m_reservedb4));
    ar->Read(&m_counter, sizeof(m_counter));
    ar->Read(&m_speed, sizeof(m_speed));
    ar->Read(&m_padc0, sizeof(m_padc0));
    ar->Read(&m_reservedc4, sizeof(m_reservedc4));
    ar->Read(&m_width, sizeof(m_width));
    ar->Read(&m_height, sizeof(m_height));
    ar->Read(&m_reservedd0, sizeof(m_reservedd0));
    ar->Read(&m_reservede0, sizeof(m_reservede0));
    ar->Read(&m_userRect1, sizeof(m_userRect1));
    ar->Read(&m_userRect2, sizeof(m_userRect2));
    ar->Read(&m_pad110, sizeof(m_pad110));
    ar->Read(&m_reserved120, sizeof(m_reserved120));
    ar->Read(&m_sparkleDelay, sizeof(m_sparkleDelay));
    ar->Read(&m_pad134, sizeof(m_pad134));
    ar->Read(&m_reserved138, sizeof(m_reserved138));
    ar->Read(&m_reserved13c, sizeof(m_reserved13c));
    ar->Read(&m_reserved140, sizeof(m_reserved140));
    ar->Read(&m_reserved144, sizeof(m_reserved144));
    ar->Read(&m_reserved148, sizeof(m_reserved148));
    ar->Read(&m_reserved14c, sizeof(m_reserved14c));
    ar->Read(&m_reserved150, sizeof(m_reserved150));
    ar->Read(&m_reserved154, sizeof(m_reserved154));
    ar->Read(&m_reserved158, sizeof(m_reserved158));
    ar->Read(&m_reserved15c, sizeof(m_reserved15c));
    ar->Read(&m_reserved160, sizeof(m_reserved160));
    ar->Read(&m_reserved164, sizeof(m_reserved164));
    ar->Read(&m_targetId, sizeof(m_targetId));
    ar->Read(&m_payloadSize, sizeof(m_payloadSize));
    if (m_payloadSize > 0) {
        m_payload = new u8[m_payloadSize];
        ar->Read(m_payload, m_payloadSize);
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001651b0, 0x5d)
b32 CLogic::ResolveTarget(void* context) {
    if (context == NULL) {
        return false;
    }
    if (m_targetId != 0) {
        m_target = LookupObjectById(m_world->ChildGroup()->m_registeredGameObjectsById, m_targetId);
    }
    return true;
}

RVA(0x00165210, 0xa2)
void CLogicMgr::Unload() {
    CObject* value = NULL;
    POSITION pos = m_templatesByName.GetStartPosition();
    CString key;
    while (pos != NULL) {
        m_templatesByName.GetNextAssoc(pos, key, value);
        if (value != NULL) {
            delete static_cast<CLogic*>(value);
        }
    }
    m_templatesByName.RemoveAll();
}

RVA(0x001652c0, 0x92)
CLogic* CLogicMgr::RegisterLogicType(LogicRecordDispatchFn dispatch, const char* key, i32 flags) {
    CLogic* logic = new CLogic(GetWorld(), m_templatesByName.GetCount());
    if (!logic->Init(dispatch, flags)) {
        if (logic != NULL) {
            delete logic;
        }
        return NULL;
    }
    m_templatesByName[key] = logic;
    return logic;
}

RVA(0x00165360, 0xf1)
CString CLogicMgr::FindLogicTypeKey(CLogic* logic) {
    CObject* value = NULL;
    POSITION pos = m_templatesByName.GetStartPosition();
    CString key;
    while (pos != NULL) {
        m_templatesByName.GetNextAssoc(pos, key, value);
        if (value != NULL && static_cast<CLogic*>(value)->GetDispatch() == logic->GetDispatch()) {
            return key;
        }
    }
    CString empty;
    return empty;
}

// The ten words that CAniFrameRecord::Parse reads in front of the cue names.
const i32 ANI_FRAME_RECORD_BYTES = 10 * sizeof(i16);

RVA(0x00165460, 0x156)
b32 CAni::Build(CSoundMgr* soundRegistry, u8* data, i32 flags) {
    m_flags = flags;
    m_durationScale = 1.0f;
    m_durationMs = 0;
    RecordBytes<CAniSource> source;
    source.m_bytes = data;
    CAniSource* header = source.m_rec;
    m_flags = header->m_flags | flags;
    data += sizeof(CAniSource);

    if (header->m_nameLengthBytes != 0) {
        m_name = new char[header->m_nameLengthBytes + 2];
        u32 i;
        for (i = 0; i < header->m_nameLengthBytes; i++) {
            m_name[i] = *data++;
        }
        m_name[i] = '\0';
    } else {
        m_name = NULL;
    }

    for (i32 recordIndex = 0; recordIndex < header->m_recordCount; recordIndex++) {
        CAniFrameRecord* record = new CAniFrameRecord;
        if (!record->Parse(soundRegistry, Span16(data))) {
            delete record;
            DeleteAll();
            return false;
        }
        m_records.Add(record);
        data += g_aniParsedCueListBytes + ANI_FRAME_RECORD_BYTES;
        m_durationMs += record->GetDurationMs();
    }
    return true;
}

RVA(0x001655c0, 0x53)
b32 CAni::LoadResource(CSoundMgr* soundRegistry, CRezItm* entry, i32 flags) {
    if (entry->GetType() != REZ_TAG_ANI) {
        return false;
    }
    m_flags = flags;
    u8* data = entry->Load();
    if (data == NULL) {
        return false;
    }
    b32 loaded = Build(soundRegistry, data, 0);
    entry->UnLoad();
    return loaded;
}

RVA(0x00165620, 0x101)
b32 CAni::LoadFile(CSoundMgr* soundRegistry, const char* filename, i32 unused) {
    CFile file;
    if (!file.Open(filename, CFile::modeRead, NULL)) {
        return false;
    }
    u32 fileSize = file.GetLength();
    u8* data = new u8[fileSize];
    if (file.Read(data, fileSize) == 0) {
        delete[] data;
        return false;
    }
    b32 loaded = Build(soundRegistry, data, 0);
    delete[] data;
    return loaded;
}

RVA(0x00165730, 0x4c)
void CAni::DeleteAll() {
    for (i32 i = 0; i < m_records.GetSize(); i++) {
        CAniFrameRecord* record = static_cast<CAniFrameRecord*>(m_records.GetAt(i));
        if (record != NULL) {
            delete record;
        }
    }
    if (m_name != NULL) {
        delete[] m_name;
        m_name = NULL;
    }
    m_records.RemoveAll();
}

RVA_COMPGEN(0x00165780, 0x1e, ??_GCAniFrameRecord@@UAEPAXI@Z)
RVA_COMPGEN(0x001657a0, 0x66, ??1CAniFrameRecord@@UAE@XZ)

RVA(0x00165810, 0xa9)
void CDDrawPaletteRegistry::Unload() {
    CObject* value = NULL;
    POSITION pos = m_palettesByName.GetStartPosition();
    CString key;
    while (pos != NULL) {
        m_palettesByName.GetNextAssoc(pos, key, value);
        if (value != NULL) {
            delete static_cast<CDDrawPaletteResource*>(value);
        }
    }
    m_palettesByName.RemoveAll();
    m_activePalette = NULL;
}

RVA(0x001658c0, 0xcc)
CDDrawPaletteResource*
CDDrawPaletteRegistry::LoadPaletteFromSource(CRezItm* src, const char* key, i32 flags) {
    u8* data = src->Load();
    if (data == NULL) {
        return NULL;
    }
    CDDrawPaletteResource* palette =
        new CDDrawPaletteResource(m_palettesByName.GetCount(), m_world);
    if (!palette->CreatePaletteFromRgb(data, flags)) {
        src->UnLoad();
        if (palette != NULL) {
            delete palette;
        }
        return NULL;
    }
    src->UnLoad();
    char name[80];
    if (key != NULL) {
        strcpy(name, key);
    } else {
        strcpy(name, src->GetName());
    }
    m_palettesByName[name] = palette;
    return palette;
}

RVA(0x00165990, 0x77)
CDDrawPaletteResource*
CDDrawPaletteRegistry::CreatePaletteFromRgb(u8* data, const char* key, i32 flags) {
    CDDrawPaletteResource* palette =
        new CDDrawPaletteResource(m_palettesByName.GetCount(), m_world);
    if (!palette->CreatePaletteFromRgb(data, flags)) {
        if (palette != NULL) {
            delete palette;
        }
        return NULL;
    }
    m_palettesByName[key] = palette;
    return palette;
}

RVA(0x00165a10, 0x77)
CDDrawPaletteResource*
CDDrawPaletteRegistry::LoadPaletteFromFile(char* path, const char* key, i32 flags) {
    CDDrawPaletteResource* palette =
        new CDDrawPaletteResource(m_palettesByName.GetCount(), m_world);
    if (!palette->LoadPaletteFromFile(path, flags)) {
        if (palette != NULL) {
            delete palette;
        }
        return NULL;
    }
    m_palettesByName[key] = palette;
    return palette;
}

RVA(0x00165a90, 0xf4)
CDDrawPaletteResource*
CDDrawPaletteRegistry::LoadPaletteFromTrailingData(CRezItm* src, const char* key, i32 flags) {
    if (src->GetType() != IMGTAG_XCP) {
        return NULL;
    }
    u8* data = src->Load();
    if (data == NULL) {
        return NULL;
    }

    i32 length = static_cast<i32>(src->GetSize());
    CDDrawPaletteResource* palette =
        new CDDrawPaletteResource(m_palettesByName.GetCount(), m_world);
    if (!palette->CreatePaletteFromTrailingData(data, length, flags)) {
        if (palette != NULL) {
            delete palette;
        }
        return NULL;
    }

    char name[80];
    if (key != NULL) {
        strcpy(name, key);
    } else {
        strcpy(name, src->GetName());
    }
    m_palettesByName[name] = palette;
    return palette;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00165b90, 0xa9)
void CDDrawPaletteRegistry::ClearPalettes() {
    CObject* value = NULL;
    POSITION pos = m_palettesByName.GetStartPosition();
    CString key;
    while (pos != NULL) {
        m_palettesByName.GetNextAssoc(pos, key, value);
        if (value != NULL) {
            delete static_cast<CDDrawPaletteResource*>(value);
        }
    }
    m_palettesByName.RemoveAll();
    m_activePalette = NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00165c40, 0xe7)
b32 CDDrawPaletteRegistry::RemovePalette(CObject* obj) {
    CDDrawPaletteResource* palette = static_cast<CDDrawPaletteResource*>(obj);
    if (m_activePalette == palette) {
        m_activePalette = NULL;
    }
    CObject* value = NULL;
    POSITION pos = m_palettesByName.GetStartPosition();
    CString key;
    while (pos != NULL) {
        m_palettesByName.GetNextAssoc(pos, key, value);
        if (value == obj) {
            m_palettesByName.RemoveKey(key);
            if (palette != NULL) {
                delete palette;
            }
            return true;
        }
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00165d30, 0x5f)
b32 CDDrawPaletteRegistry::RemovePaletteByName(const char* key) {
    CDDrawPaletteResource* palette = MapFind<CDDrawPaletteResource>(m_palettesByName, key);
    if (palette == NULL) {
        return false;
    }
    if (m_activePalette == palette) {
        m_activePalette = NULL;
    }
    m_palettesByName.RemoveKey(key);
    delete palette;
    return true;
}

RVA_COMPGEN(0x00165db0, 0x1e, ??_GCDDrawPaletteResource@@UAEPAXI@Z)
RVA_COMPGEN(0x00165dd0, 0x5b, ??1CDDrawPaletteResource@@UAE@XZ)

RVA(0x00165e30, 0x27)
b32 CArchiver::SetName(const char* name, i32 mode, i32 option) {
    m_name = name;
    m_mode = mode;
    m_option = option;
    return true;
}

RVA(0x00165e60, 0x82)
b32 CFileMem::Open() {
    if (m_name.IsEmpty()) {
        return false;
    }

    if (WantRead()) {
        CFile* file = &m_file;
        if (!file->Open(m_name, CFile::modeRead, NULL)) {
            return false;
        }
        m_length = file->GetLength();
        m_offset = 0;
        return true;
    }

    CFile* file = &m_file;
    if (!file->Open(m_name, CFile::modeCreate | CFile::modeWrite, NULL)) {
        return false;
    }
    m_length = 0;
    m_offset = 0;
    return true;
}

RVA(0x00165ef0, 0xf)
b32 CFileMem::Ready() {
    CFile* file = &m_file;
    file->Close();
    return true;
}

RVA(0x00165f00, 0x48)
b32 CFileMem::Read(void* buf, i32 n) {
    if (buf == NULL) {
        return false;
    }
    if (n == 0) {
        return false;
    }
    CFile* file = &m_file;
    if (file->Read(buf, n) != static_cast<u32>(n)) {
        return false;
    }
    m_offset += n;
    return true;
}

RVA(0x00165f50, 0x45)
b32 CFileMem::Write(const void* buf, i32 n) {
    if (buf == NULL) {
        return false;
    }
    if (n == 0) {
        return false;
    }
    CFile* file = &m_file;
    file->Write(buf, n);
    m_length += n;
    m_offset += n;
    return true;
}

RVA(0x00165fa0, 0x93)
void CTransientPixel::Render(CVirtPage* backBuffer, CVirtPage* overlay) {
    overlay->GetSurface()->PutPixel(m_screenX, m_screenY, m_pixelValue);
    backBuffer->GetSurface()->PutPixel(m_screenX, m_screenY, m_pixelValue);
}

RVA(0x00166040, 0x66)
b32 CTransientImage::SetImageByName(const char* imageSetName, i32 frameIndex) {
    m_image = GetWorld()->FindFrame(imageSetName, frameIndex);
    return m_image != NULL;
}

RVA(0x001660b0, 0x33)
void CTransientImage::Render(CVirtPage* backBuffer, CVirtPage* overlay) {
    m_image->RenderImage(this, backBuffer);
    if (overlay->GetSurface() != NULL
        && !HAS(overlay->m_flags, RENDER_BUFFER_SKIP_TRANSIENT_OVERLAY_DRAW)) {
        m_image->RenderImage(this, overlay);
    }
}
