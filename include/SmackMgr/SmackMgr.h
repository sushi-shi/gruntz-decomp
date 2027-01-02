#ifndef GRUNTZ_CSMACKMGR_H
#define GRUNTZ_CSMACKMGR_H

#include <rva.h>

#include <DDrawMgr/ColorDepth.h>
#include <Enums.h>
#include <Ints.h>
#include <SmackMgr/FecMgr.h>
#include <Wap32/Object.h>

#include <ddraw.h>
#include <stddef.h>

union SmackSource {
    const char* m_path;
    i32 m_handle;
};

struct SmackTag;
class CWnd;
struct DDModeInfo;

GZ_ENUM_BEGIN(MovieLayout)
    MOVIE_ZOOM = 0,

    MOVIE_DEST_RECT = 1,

    MOVIE_SINGLE = 2,

    MOVIE_FULL_SCREEN = 3
GZ_ENUM_END(MovieLayout)

GZ_ENUM_CONST_BEGIN(MovieLoopCount)
    MOVIE_LOOP_ENDLESS = -1
GZ_ENUM_CONST_END(MovieLoopCount)

GZ_ENUM_FLAGS_BEGIN(MovieOpenFlags, i32)
    MOVIE_OPEN_DEFAULT = 0,
    MOVIE_OPEN_INTERLACED = 0x1,
    MOVIE_OPEN_USE_ORIGIN = 0x10
GZ_ENUM_FLAGS_END(MovieOpenFlags, i32)
GZ_ENUM_FLAGS_OPS(MovieOpenFlags)

GZ_ENUM_FLAGS_BEGIN(MoviePumpFlags, i32)
    MOVIE_PUMP_SKIP_ON_KEY = 0x1,
    MOVIE_PUMP_SKIP_ON_MOUSE = 0x100
GZ_ENUM_FLAGS_END(MoviePumpFlags, i32)
GZ_ENUM_FLAGS_OPS(MoviePumpFlags)

GZ_ENUM_BEGIN(MoviePlaybackResult)
    MOVIE_RESULT_ERROR = 0,
    MOVIE_RESULT_KEY_SKIP = 1,
    MOVIE_RESULT_MOUSE_SKIP = 0x100,
    MOVIE_RESULT_FINISHED = 0x11111111
GZ_ENUM_END(MoviePlaybackResult)

struct PLAYLISTINFOSTRUCT {
    char* m_src;
    i32 m_entryId;
    MovieLayout m_layout;
    MovieOpenFlags m_openFlags;
    POINT* m_origin;
    RECT* m_rect;
    MoviePumpFlags m_pumpFlags;
    i32 m_count;
};

typedef CArray<PLAYLISTINFOSTRUCT*, PLAYLISTINFOSTRUCT*> CMoviePlaylist;

class CSmackMgr {
    inline void DecodeFrame();
    inline void ClearPrimary();

public:
    CSmackMgr() {
        m_window = NULL;
        m_initialized = false;
        m_smackHandle = NULL;
        m_directDraw2 = NULL;
        m_directDraw = NULL;
        m_primary = NULL;
        m_primaryRaw = NULL;
        m_srcSurf = NULL;
        m_srcSurfRaw = NULL;
        m_borrowedDisplayResources = false;
        m_palette = NULL;
        m_frameDecoded = false;
        m_layout = MOVIE_ZOOM;
        m_scaleX = 0;
        m_scaleY = 0;
        m_destRect = NULL;
        m_originX = 0;
        m_originY = 0;
        m_interlaced = false;
        m_smackBufMode = 0;
        m_videoWnd = NULL;
        m_directSound = NULL;
    }

    i32 Init(HWND window, DDModeInfo* mode, u32 coopFlags);
    i32 SelectSmackBufferFormat16();
    i32 AddToPlaylist(
        const char* src,
        i32 openArg,
        MovieLayout mode,
        MovieOpenFlags openFlags,
        POINT* origin,
        RECT* rect,
        MoviePumpFlags pumpFlags,
        i32 count
    );
    i32 RemoveFromPlaylist(i32 idx);
    i32 ClearPlaylist();

    void ReleaseDisplay();
    void ResetPalette();
    void InitPalette(HWND hWnd);
    i32 BlitRect(i32 col, i32 row, i32 nCols, i32 nRows);
    i32 Configure(MovieLayout mode, MovieOpenFlags openFlags, POINT* origin, RECT* rect);
    i32 CreateSourceSurface();
    void UploadPalette();

    i32 Init(
        HWND wnd,
        IDirectDraw2* dd2,
        IDirectDrawSurface* primary,
        DDSURFACEDESC desc,
        struct IDirectSound* dsound
    );

    i32 Open(
        const char* path,
        i32 entryId,
        MovieLayout mode,
        MovieOpenFlags openFlags,
        POINT* origin,
        RECT* rect
    );
    ~CSmackMgr();

    int CreateVideoWindow(DDModeInfo* mode, u32 coopFlags);
    void Term();
    i32
    Open(const char* src, MovieLayout mode, MovieOpenFlags openFlags, POINT* origin, RECT* rect);
    i32 Open(i32 srcHandle, MovieLayout mode, MovieOpenFlags openFlags, POINT* origin, RECT* rect);
    MoviePlaybackResult Play(MoviePumpFlags pumpFlags, i32 count);

    i32 PlayFrame(IDirectDrawSurface* target, i32 loops);
    i32 CloseSmacker();
    MoviePlaybackResult PlayList(i32 loops);
    i32 NextFrame();

    HWND m_window;
    b32 m_initialized;
    b32 m_streamOpen;
    b32 m_borrowedDisplayResources;

    SmackTag* m_smackHandle;
    IDirectDraw2* m_directDraw2;
    IDirectDraw* m_directDraw;

    IDirectDrawSurface* m_primary;
    IDirectDrawSurface* m_primaryRaw;
    IDirectDrawSurface* m_srcSurf;

    IDirectDrawSurface* m_srcSurfRaw;
    IDirectDrawPalette* m_palette;

    DDSURFACEDESC m_primaryDesc;

    DDSURFACEDESC m_srcDesc;

    PALETTEENTRY m_palEntries[0x100];
    struct IDirectSound* m_directSound;

    b32 m_frameDecoded;
    u32 m_smackBufMode;

    MovieLayout m_layout;
    u32 m_screenWidth;
    u32 m_screenHeight;

    ColorDepth m_bpp;
    i32 m_scaleX;
    i32 m_scaleY;
    i32 m_originX;
    i32 m_originY;
    RECT* m_destRect;
    b32 m_interlaced;
    CWnd* m_videoWnd;
    CFecMgr m_fecMgr;

    CMoviePlaylist m_playlist;
    i32 m_loopCount;
};

inline CSmackMgr::~CSmackMgr() {
    Term();
}

#endif // GRUNTZ_CSMACKMGR_H
