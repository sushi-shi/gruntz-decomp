#include <SmackMgr/StdAfx.h>

#include <rva.h>

#include <SmackMgr/SmackMgr.h>

#include <ComOutRef.h>
#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/DDPalette.h>
#include <DDrawMgr/PaletteSize.h>
#include <DDrawMgr/PixelShift.h>
#include <Ints.h>
#include <RectMacros.h>
#include <SafeDelete.h>
#include <SmackMgr/FecMgr.h>
#include <SmackMgr/SmackMgrInline.h>
#include <Wap32/ScreenGeometry.h>

#include <ddraw.h>
#include <smack.h>
#include <stdio.h>
#include <string.h>

#undef u8
#undef u16
#undef u32
#undef u64
#undef s8
#undef s16
#undef s32
#undef s64

RVA(0x0017c040, 0x25d)
b32 CSmackMgr::Init(HWND window, DDModeInfo* mode, u32 coopFlags) {
    if (m_initialized) {
        return false;
    }
    if (window == NULL) {
        return false;
    }

    DDModeInfo info;
    if (mode != NULL) {
        info = *mode;
    } else {
        info.m_width = SCREEN_W_PX;
        info.m_height = SCREEN_H_PX;
        info.m_bpp = BPP_PALETTED_8;
    }

    m_borrowedDisplayResources = false;
    if (DirectDrawCreate(NULL, &m_directDraw, NULL) != DD_OK) {
        return false;
    }
    if (m_directDraw->QueryInterface(IID_IDirectDraw2, PtrOut(&m_directDraw2)) != DD_OK) {
        // Retail bug: the DirectDraw object is kept; the failures below go through ReleaseDisplay.
        return false;
    }
    if (m_directDraw2->SetCooperativeLevel(window, coopFlags) != DD_OK) {
        ReleaseDisplay();
        return false;
    }
    if (m_directDraw2->SetDisplayMode(info.m_width, info.m_height, IDX(info.m_bpp), 0, 0)
        != DD_OK) {
        ReleaseDisplay();
        return false;
    }

    memset(&m_primaryDesc, 0, sizeof(m_primaryDesc));
    m_primaryDesc.dwSize = sizeof(DDSURFACEDESC);
    m_primaryDesc.dwFlags = DDSD_CAPS;
    m_primaryDesc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
    if (m_directDraw2->CreateSurface(&m_primaryDesc, &m_primaryRaw, NULL) != DD_OK) {
        ReleaseDisplay();
        return false;
    }

    HRESULT hr = m_primaryRaw->QueryInterface(IID_IDirectDrawSurface3, PtrOut(&m_primary));
    if (hr != DD_OK) {
        return false;
    }

    InitPalette(window);

    // Retail bug: here and below mode is read although it may be NULL. The default mode was put
    // into info for that case.
    if (mode->m_bpp == BPP_PALETTED_8) {
        if (m_directDraw2->CreatePalette(DDPCAPS_8BIT, m_palEntries, &m_palette, NULL) != DD_OK) {
            ReleaseDisplay();
            return false;
        }
        m_primary->SetPalette(m_palette);
        m_smackBufMode = 0;
    }

    if (mode->m_bpp == BPP_RGB_24) {
        ReleaseDisplay();
        return false;
    }
    if (mode->m_bpp == BPP_RGB_16) {
        if (!SelectSmackBufferFormat16()) {
            ReleaseDisplay();
            return false;
        }
    }

    m_screenWidth = info.m_width;
    m_srcSurf = NULL;
    m_srcSurfRaw = NULL;
    m_screenHeight = info.m_height;
    m_bpp = info.m_bpp;
    m_window = window;
    m_streamOpen = false;
    ShowCursor(false);
    m_initialized = true;
    ClearPlaylist();
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0017c2a0, 0x14e)
int CSmackMgr::CreateVideoWindow(DDModeInfo* mode, u32 coopFlags) {
    CString cls(AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW, NULL, NULL, NULL));
    if (m_videoWnd != NULL) {
        return false;
    }
    m_videoWnd = new CWnd;
    if (!m_videoWnd->CreateEx(
            WS_EX_TOPMOST,
            cls,
            "Smacker Video Window",
            WS_POPUP | WS_VISIBLE,
            0,
            0,
            GetSystemMetrics(SM_CXSCREEN),
            GetSystemMetrics(SM_CYSCREEN),
            NULL,
            NULL,
            NULL
        )) {
        return false;
    }
    m_videoWnd->SetFocus();

    return Init(m_videoWnd->GetSafeHwnd(), mode, coopFlags);
}

RVA(0x0017c3f0, 0x120)
b32 CSmackMgr::Init(
    HWND wnd,
    IDirectDraw2* dd2,
    IDirectDrawSurface* primary,
    DDSURFACEDESC desc,
    IDirectSound* dsound
) {
    if (!wnd || !dd2 || !primary) {
        return false;
    }
    m_directDraw2 = dd2;
    m_borrowedDisplayResources = true;
    m_primary = primary;
    InitPalette(wnd);
    ColorDepth bpp = static_cast<ColorDepth>(desc.ddpfPixelFormat.dwRGBBitCount);
    if (bpp == BPP_PALETTED_8) {
        if (m_directDraw2->CreatePalette(DDPCAPS_8BIT, m_palEntries, &m_palette, NULL) != DD_OK) {
            ReleaseDisplay();
            return false;
        }
        m_primary->SetPalette(m_palette);
        m_smackBufMode = 0;
    }
    if (bpp == BPP_RGB_24) {
        ReleaseDisplay();
        return false;
    }
    if (bpp == BPP_RGB_16) {
        if (!SelectSmackBufferFormat16()) {
            ReleaseDisplay();
            return false;
        }
    }
    m_screenWidth = desc.dwWidth;
    m_screenHeight = desc.dwHeight;
    m_bpp = bpp;
    m_window = wnd;
    m_streamOpen = false;
    m_srcSurf = NULL;
    m_srcSurfRaw = NULL;
    m_directSound = dsound;
    ShowCursor(false);
    m_initialized = true;
    ClearPlaylist();
    return true;
}

RVA(0x0017c510, 0x5e)
void CSmackMgr::Term() {
    if (!m_initialized) {
        return;
    }
    CloseSmacker();
    ClearPlaylist();
    m_window = NULL;
    m_initialized = false;
    ReleaseDisplay();
    if (m_videoWnd) {
        m_videoWnd->DestroyWindow();
        delete m_videoWnd;
        m_videoWnd = NULL;
    }
    ShowCursor(true);
}

RVA(0x0017c570, 0xc0)
b32 CSmackMgr::Open(
    const char* src,
    MovieLayout mode,
    MovieOpenFlags openFlags,
    POINT* origin,
    RECT* rect
) {
    if (!m_initialized) {
        return false;
    }

    m_layout = mode;
    SmackSoundUseDirectSound(m_directSound);

    u32 smackOpenFlags = 0;
    // Retail bug: the flags are compared as a whole, so an interlaced movie with an origin of its
    // own is opened as a plain one. Configure tests the single bit.
    if (openFlags == MOVIE_OPEN_INTERLACED) {
        m_interlaced = true;
        smackOpenFlags = SMACKYINTERLACE;
    } else {
        m_interlaced = false;
    }
    smackOpenFlags |= SMACKTRACKS;
    m_smackHandle = SmackOpen(src, smackOpenFlags, SMACKAUTOEXTRA);
    if (!m_smackHandle) {
        return false;
    }
    m_streamOpen = true;
    b32 opened = Configure(mode, openFlags, origin, rect);
    if (!opened) {
        SAFE_RELEASE(m_srcSurf);
        SAFE_RELEASE(m_srcSurfRaw);
        CloseSmacker();
    }
    return opened;
}

RVA(0x0017c630, 0xc0)
b32 CSmackMgr::Open(
    i32 srcHandle,
    MovieLayout mode,
    MovieOpenFlags openFlags,
    POINT* origin,
    RECT* rect
) {
    if (!m_initialized) {
        return false;
    }

    m_layout = mode;
    SmackSoundUseDirectSound(m_directSound);

    u32 smackOpenFlags = 0;
    // Retail bug: as above, an interlaced movie with an origin of its own is opened as a plain one.
    if (openFlags == MOVIE_OPEN_INTERLACED) {
        smackOpenFlags = SMACKYINTERLACE;
        m_interlaced = true;
    } else {
        m_interlaced = false;
    }
    smackOpenFlags |= SMACKFILEHANDLE | SMACKTRACKS;

    SmackSource src;
    src.m_handle = srcHandle;
    m_smackHandle = SmackOpen(src.m_path, smackOpenFlags, SMACKAUTOEXTRA);
    if (!m_smackHandle) {
        return false;
    }
    m_streamOpen = true;
    b32 opened = Configure(mode, openFlags, origin, rect);
    if (!opened) {
        SAFE_RELEASE(m_srcSurf);
        SAFE_RELEASE(m_srcSurfRaw);
        CloseSmacker();
    }
    return opened;
}

RVA(0x0017c6f0, 0x9c)
b32 CSmackMgr::Open(
    const char* path,
    i32 entryId,
    MovieLayout mode,
    MovieOpenFlags openFlags,
    POINT* origin,
    RECT* rect
) {
    if (!m_initialized) {
        return false;
    }
    if (!m_fecMgr.Init()) {
        return false;
    }
    if (!m_fecMgr.OpenArchive(path)) {
        m_fecMgr.Close();
        return false;
    }
    i32 handle = m_fecMgr.SeekFile(entryId);
    if (handle == 0) {
        m_fecMgr.Close();
        return false;
    }
    if (!Open(handle, mode, openFlags, origin, rect)) {
        m_fecMgr.Close();
        return false;
    }
    return true;
}

RVA(0x0017c790, 0x14a)
MoviePlaybackResult CSmackMgr::Play(MoviePumpFlags pumpFlags, i32 count) {
    if (!m_initialized || count < MOVIE_LOOP_ENDLESS || count == 0) {
        return MOVIE_RESULT_ERROR;
    }
    m_loopCount = 1;
    MSG msg;
    for (;;) {
        if (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_SYSKEYDOWN) {
                continue;
            }
            if (msg.message == WM_SYSKEYUP) {
                continue;
            }
            if (msg.message == WM_KEYDOWN) {
                if (HAS(pumpFlags, MOVIE_PUMP_SKIP_ON_KEY)) {
                    return MOVIE_RESULT_KEY_SKIP;
                }
                continue;
            }
            if (msg.message == WM_LBUTTONDOWN || msg.message == WM_RBUTTONDOWN
                || msg.message == WM_LBUTTONDBLCLK || msg.message == WM_RBUTTONDBLCLK) {
                if (HAS(pumpFlags, MOVIE_PUMP_SKIP_ON_MOUSE)) {
                    return MOVIE_RESULT_MOUSE_SKIP;
                }
                continue;
            }
            // Retail bug: WM_QUIT is taken out of the queue here and lost, so when the window is
            // closed during a movie the game goes on without one and never ends.
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        } else {
            if (SmackWait(m_smackHandle)) {
                continue;
            }
            if (NextFrame()) {
                continue;
            }
            if (count != MOVIE_LOOP_ENDLESS && ++m_loopCount > count) {
                return MOVIE_RESULT_FINISHED;
            }
            SmackSoundOnOff(m_smackHandle, 0);
            SmackGoto(m_smackHandle, 1);
            SmackSoundOnOff(m_smackHandle, 1);
        }
    }
}

RVA(0x0017c8e0, 0xca)
b32 CSmackMgr::PlayFrame(IDirectDrawSurface* target, i32 loops) {
    if (!target || !m_initialized || loops < MOVIE_LOOP_ENDLESS || loops == 0) {
        return false;
    }
    b32 result = true;
    if (m_loopCount == 0) {
        m_loopCount = 1;
    }
    if (SmackWait(m_smackHandle) == 0) {
        IDirectDrawSurface* primary = m_primary;
        m_primary = target;
        result = NextFrame();
        if (!result) {
            if (loops == MOVIE_LOOP_ENDLESS || ++m_loopCount <= loops) {
                SmackSoundOnOff(m_smackHandle, 0);
                SmackGoto(m_smackHandle, 1);
                SmackSoundOnOff(m_smackHandle, 1);
                result = true;
            }
        }
        m_primary = primary;
    }
    if (!result) {
        m_loopCount = 0;
    }
    return result;
}

RVA(0x0017c9b0, 0x5b)
b32 CSmackMgr::CloseSmacker() {
    if (!m_streamOpen) {
        return false;
    }
    m_fecMgr.Close();
    if (!m_smackHandle) {
        return false;
    }
    // Retail bug: the source surface of the movie is not released here, and the next Open puts
    // another one in its place.
    SmackClose(m_smackHandle);
    m_smackHandle = NULL;
    SAFE_DELETE(m_destRect);
    m_streamOpen = false;
    return true;
}

RVA(0x0017ca10, 0x49)
void CSmackMgr::UploadPalette() {
    u8* src = m_smackHandle->Palette;
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        m_palEntries[i].peRed = *src++;
        m_palEntries[i].peGreen = *src++;
        m_palEntries[i].peBlue = *src++;
    }
    m_palette->SetEntries(0, 0, PALETTE_ENTRY_COUNT, m_palEntries);
}

RVA(0x0017ca60, 0x35)
void CSmackMgr::ResetPalette() {
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        m_palEntries[i].peRed = 0;
        m_palEntries[i].peGreen = 0;
        m_palEntries[i].peBlue = 0;
    }
    m_palette->SetEntries(0, 0, PALETTE_ENTRY_COUNT, m_palEntries);
}

RVA(0x0017caa0, 0x13b)
b32 CSmackMgr::NextFrame() {
    if (m_smackHandle->NewPalette && m_bpp == BPP_PALETTED_8) {
        UploadPalette();
    }
    DecodeFrame();
    if (m_layout != MOVIE_DEST_RECT) {
        while (SmackToBufferRect(m_smackHandle, 0) != 0) {
            BlitRect(
                m_smackHandle->LastRectx,
                m_smackHandle->LastRecty,
                m_smackHandle->LastRectw,
                m_smackHandle->LastRecth
            );
        }
    } else {
        BlitRect(0, 0, m_smackHandle->Width, m_smackHandle->Height);
    }
    Smack* s = m_smackHandle;
    if (s->FrameNum == s->Frames - 1) {
        return false;
    }
    SmackNextFrame(s);
    return true;
}

RVA(0x0017cbe0, 0x97)
b32 CSmackMgr::CreateSourceSurface() {
    memset(&m_srcDesc, 0, sizeof(m_srcDesc));
    m_srcDesc.dwSize = sizeof(m_srcDesc);
    m_srcDesc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
    m_srcDesc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY;
    m_srcDesc.dwHeight = m_smackHandle->Height;
    m_srcDesc.dwWidth = m_smackHandle->Width;
    if (m_directDraw2->CreateSurface(&m_srcDesc, &m_srcSurfRaw, NULL) != DD_OK) {
        return false;
    }
    if (m_srcSurfRaw->QueryInterface(IID_IDirectDrawSurface3, PtrOut(&m_srcSurf)) != DD_OK) {
        return false;
    }
    if (m_bpp == BPP_PALETTED_8) {
        m_srcSurf->SetPalette(m_palette);
    }
    return true;
}

RVA(0x0017cc80, 0x109)
void CSmackMgr::ReleaseDisplay() {
    SAFE_RELEASE(m_srcSurf);
    SAFE_RELEASE(m_srcSurfRaw);
    // Retail bug: the first Init has not set m_bpp yet when it fails and comes here, and
    // ResetPalette goes through m_palette without asking.
    if (m_bpp == BPP_PALETTED_8) {
        ResetPalette();
    }
    if (m_primary) {
        ClearPrimary();
    }
    // Retail bug: m_palette is never borrowed. Init makes one for a borrowed screen too, and that
    // one is leaked.
    if (!m_borrowedDisplayResources) {
        SAFE_RELEASE(m_palette);
        SAFE_RELEASE(m_primary);
        SAFE_RELEASE(m_primaryRaw);
        if (m_directDraw2) {
            m_directDraw2->RestoreDisplayMode();
            m_directDraw2->Release();
            m_directDraw2 = NULL;
        }
        SAFE_RELEASE(m_directDraw);
    }
}

RVA(0x0017cd90, 0x58)
void CSmackMgr::InitPalette(HWND hWnd) {
    HDC hdc = GetDC(hWnd);
    GetSystemPaletteEntries(hdc, 0, PALETTE_ENTRY_COUNT, m_palEntries);
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        m_palEntries[i].peRed = 0;
        m_palEntries[i].peBlue = 0;
        m_palEntries[i].peGreen = 0;
        m_palEntries[i].peFlags = PC_NOCOLLAPSE;
    }
    ReleaseDC(hWnd, hdc);
}

RVA(0x0017cdf0, 0x1c6)
i32 CSmackMgr::BlitRect(i32 x, i32 y, i32 w, i32 h) {
    RECT dst, src;
    if (m_destRect != NULL) {
        SET_RECT_COMPONENTS(
            dst,
            m_destRect->left,
            m_destRect->top,
            m_destRect->right,
            m_destRect->bottom
        );
    } else {
        SET_RECT_COMPONENTS(
            dst,
            x * m_scaleX + m_originX,
            y * m_scaleY + m_originY,
            w * m_scaleX + dst.left,
            h * m_scaleY + dst.top
        );
    }
    SET_RECT_COMPONENTS(src, x, y, x + w, y + h);

    for (;;) {
        HRESULT hr;
        if (m_scaleX == 1 && m_scaleY == 1 && m_destRect == NULL) {
            hr = m_primary->BltFast(dst.left, dst.top, m_srcSurf, &src, DDBLTFAST_WAIT);
            if (hr != DDERR_SURFACELOST) {
                return hr;
            }
            if (m_primary->IsLost() == DDERR_SURFACELOST && m_primary->Restore() == DD_OK) {
                if (m_bpp == BPP_PALETTED_8) {
                    m_primary->SetPalette(m_palette);
                    UploadPalette();
                }
            } else {
                hr = m_srcSurf->IsLost();
                if (hr != DDERR_SURFACELOST) {
                    return hr;
                }
                hr = m_srcSurf->Restore();
                if (hr != DD_OK) {
                    return hr;
                }
            }
        } else {
            hr = m_primary->Blt(&dst, m_srcSurf, &src, DDBLT_WAIT, NULL);
            if (hr != DDERR_SURFACELOST) {
                return hr;
            }
            if (m_primary->IsLost() == DDERR_SURFACELOST && m_primary->Restore() == DD_OK) {
                if (m_bpp == BPP_PALETTED_8) {
                    m_primary->SetPalette(m_palette);
                    UploadPalette();
                }
            } else {
                hr = m_srcSurf->IsLost();
                if (hr != DDERR_SURFACELOST) {
                    return hr;
                }
                hr = m_srcSurf->Restore();
                if (hr != DD_OK) {
                    return hr;
                }
            }
        }
    }
}

RVA(0x0017cfc0, 0x2f0)
b32 CSmackMgr::Configure(MovieLayout mode, MovieOpenFlags openFlags, POINT* origin, RECT* rect) {
    if (origin) {
        if (origin->x > m_screenWidth) {
            return false;
        }
        if (origin->y > m_screenHeight) {
            return false;
        }
    }
    if (rect) {
        if (rect->left > rect->right) {
            return false;
        }
        if (rect->top > rect->bottom) {
            return false;
        }
        if (static_cast<u32>(rect->right) > m_screenWidth) {
            return false;
        }
        if (static_cast<u32>(rect->bottom) > m_screenHeight) {
            return false;
        }
    }
    if (m_smackHandle->Width > m_screenWidth) {
        return false;
    }
    if (m_smackHandle->Height > m_screenHeight) {
        return false;
    }
    if (!CreateSourceSurface()) {
        return false;
    }

    switch (mode) {
        case MOVIE_ZOOM:
            m_scaleX = m_screenWidth / m_smackHandle->Width;
            m_scaleY = m_screenHeight / m_smackHandle->Height;
            if (HAS(openFlags, MOVIE_OPEN_USE_ORIGIN)) {
                if (!origin) {
                    return false;
                }
                m_originX = origin->x;
                m_originY = origin->y;
            } else {
                m_originX = (m_screenWidth - m_scaleX * m_smackHandle->Width) >> 1;
                m_originY = (m_screenHeight - m_scaleY * m_smackHandle->Height) >> 1;
            }
            break;
        case MOVIE_SINGLE:
            m_scaleX = 1;
            m_scaleY = 1;
            if (HAS(openFlags, MOVIE_OPEN_USE_ORIGIN)) {
                if (!origin) {
                    return false;
                }
                m_originX = origin->x;
                m_originY = origin->y;
            } else {
                m_originX = (m_screenWidth - m_smackHandle->Width) >> 1;
                m_originY = (m_screenHeight - m_smackHandle->Height) >> 1;
            }
            break;
        case MOVIE_FULL_SCREEN:
            if (m_screenWidth % m_smackHandle->Width == 0
                && m_screenHeight % m_smackHandle->Height == 0) {
                m_scaleX = m_screenWidth / m_smackHandle->Width;
                m_scaleY = m_screenHeight / m_smackHandle->Height;
                if (HAS(openFlags, MOVIE_OPEN_USE_ORIGIN)) {
                    if (!origin) {
                        return false;
                    }
                    m_originX = origin->x;
                    m_originY = origin->y;
                } else {
                    m_originX = (m_screenWidth - m_scaleX * m_smackHandle->Width) >> 1;
                    m_originY = (m_screenHeight - m_scaleY * m_smackHandle->Height) >> 1;
                }
            } else {
                m_scaleX = 1;
                m_scaleY = 1;
                m_originX = 0;
                m_originY = 0;
                m_destRect = new RECT;
                m_destRect->top = 0;
                m_destRect->left = 0;
                m_destRect->bottom = m_screenHeight;
                m_destRect->right = m_screenWidth;
                m_layout = MOVIE_DEST_RECT;
            }
            break;
        case MOVIE_DEST_RECT:
            m_scaleX = 1;
            m_scaleY = 1;
            m_originX = 0;
            m_originY = 0;
            if (!rect) {
                return false;
            }
            m_destRect = new RECT;
            *m_destRect = *rect;
            break;
        default:
            return false;
    }

    if (m_interlaced) {
        m_scaleY = 1;
    }
    m_frameDecoded = false;
    m_loopCount = 0;
    return true;
}

RVA(0x0017d2b0, 0xe4)
b32 CSmackMgr::SelectSmackBufferFormat16() {
    i32 r = 0;
    i32 g = 0;
    i32 b = 0;
    i32 i;
    u32 m;
    DDSURFACEDESC desc;

    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    if (m_directDraw2->GetDisplayMode(&desc) != DD_OK) {
        return false;
    }

    m = desc.ddpfPixelFormat.dwRBitMask;
    for (i = 0; i < 32; i++) {
        if ((m & 1) == 1) {
            r++;
        }
        m >>= 1;
    }
    m = desc.ddpfPixelFormat.dwGBitMask;
    for (i = 0; i < 32; i++) {
        if ((m & 1) == 1) {
            g++;
        }
        m >>= 1;
    }
    m = desc.ddpfPixelFormat.dwBBitMask;
    for (i = 0; i < 32; i++) {
        if ((m & 1) == 1) {
            b++;
        }
        m >>= 1;
    }

    if (r == RGB555_CHANNEL_BITS && g == RGB555_CHANNEL_BITS && b == RGB555_CHANNEL_BITS) {
        m_smackBufMode = SMACKBUFFER555;
        return true;
    }
    if (r == RGB555_CHANNEL_BITS && g == RGB565_GREEN_BITS && b == RGB555_CHANNEL_BITS) {
        m_smackBufMode = SMACKBUFFER565;
        return true;
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0017d3a0, 0x259)
b32 CSmackMgr::AddToPlaylist(
    const char* src,
    i32 openArg,
    MovieLayout mode,
    MovieOpenFlags openFlags,
    POINT* origin,
    RECT* rect,
    MoviePumpFlags pumpFlags,
    i32 count
) {
    if (!m_initialized) {
        return false;
    }
    if (src == NULL) {
        return false;
    }

    PLAYLISTINFOSTRUCT* rec = new PLAYLISTINFOSTRUCT;
    rec->m_src = new char[strlen(src) + 1];
    strcpy(rec->m_src, src);
    rec->m_entryId = openArg;
    rec->m_layout = mode;
    rec->m_openFlags = openFlags;
    if (origin != NULL) {
        rec->m_origin = new POINT;
        *rec->m_origin = *origin;
    } else {
        rec->m_origin = NULL;
    }
    if (rect != NULL) {
        rec->m_rect = new RECT;
        *rec->m_rect = *rect;
    } else {
        rec->m_rect = NULL;
    }
    rec->m_pumpFlags = pumpFlags;
    rec->m_count = count;
    m_playlist.Add(rec);
    return true;
}

RVA(0x0017d600, 0xad)
b32 CSmackMgr::RemoveFromPlaylist(i32 idx) {
    if (!m_initialized) {
        return false;
    }
    if (m_playlist.GetSize() < idx) {
        return false;
    }

    PLAYLISTINFOSTRUCT* rec = m_playlist[idx - 1];
    SAFE_DELETE_ARRAY(rec->m_src);
    SAFE_DELETE(rec->m_origin);
    SAFE_DELETE(rec->m_rect);

    m_playlist.RemoveAt(idx - 1);
    delete rec;
    return true;
}

RVA(0x0017d6b0, 0x70)
b32 CSmackMgr::ClearPlaylist() {
    if (!m_initialized) {
        return false;
    }
    i32 count = m_playlist.GetSize();
    for (i32 i = 0; i < count; i++) {
        if (!RemoveFromPlaylist(1)) {
            return false;
        }
    }

    m_playlist.RemoveAll();
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0017d720, 0x188)
MoviePlaybackResult CSmackMgr::PlayList(i32 loops) {
    if (!m_initialized || loops < MOVIE_LOOP_ENDLESS || loops == 0) {
        return MOVIE_RESULT_ERROR;
    }
    i32 iter = 1;
    do {
        for (i32 i = 0; i < m_playlist.GetSize(); i++) {
            PLAYLISTINFOSTRUCT* clip = m_playlist[i];
            if (clip->m_src == NULL) {
                return MOVIE_RESULT_ERROR;
            }
            if (clip->m_entryId == 0) {
                if (!Open(
                        clip->m_src,
                        clip->m_layout,
                        clip->m_openFlags,
                        clip->m_origin,
                        clip->m_rect
                    )) {
                    return MOVIE_RESULT_ERROR;
                }
            } else {
                if (!Open(
                        clip->m_src,
                        clip->m_entryId,
                        clip->m_layout,
                        clip->m_openFlags,
                        clip->m_origin,
                        clip->m_rect
                    )) {
                    return MOVIE_RESULT_ERROR;
                }
            }
            MoviePlaybackResult result = Play(m_playlist[i]->m_pumpFlags, m_playlist[i]->m_count);
            if (result != MOVIE_RESULT_FINISHED) {
                CloseSmacker();
                return result;
            }
            if (m_primary != NULL) {
                ClearPrimary();
            }
            CloseSmacker();
        }
        // Retail bug: loops may be -1, which means without end in Play, but here the list is then
        // played once.
        iter++;
    } while (iter <= loops);
    return MOVIE_RESULT_FINISHED;
}
