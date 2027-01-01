#ifndef GRUNTZ_DDRAWMGR_CDDRAWSURFACEMGR_H
#define GRUNTZ_DDRAWMGR_CDDRAWSURFACEMGR_H

#include <rva.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/WorldInitError.h>
#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>
#include <Wap32/Object.h>

struct CSnapshotHeader {
    i32 m_version;
    i32 m_month;
    i32 m_day;
    i32 m_year;
    char m_name[256];
    u32 m_childCount;
    u32 m_objIdCounter;
    // @identity-TODO: SaveSnapshot zeroes and writes the complete header;
    // LoadSnapshot reads this tail but assigns no meaning to its bytes.
    char m_reserved[8];
};

class CWapObj;
class CDisplayBuffers;
class CTransientDrawList;
class CImageSet;
class CDynamicMgr;
class CImageSetRegistry;
class CLogicMgr;
class CDDrawPaletteRegistry;
class CSoundMgr;
class CAniMgr;
class CDirectDrawMgr;
class SoundStream;

class CWap;
class CArchiver;

typedef i32(__cdecl* WorldSerializationCallback)(CWap*, CArchiver*, SerialMode, LogicTypeId, void*);

typedef b32(__cdecl* SurfaceRestoreFn)();

GZ_ENUM_FLAGS_BEGIN(DDrawSurfaceMgrFlags, i32)
    SURFACEMGR_SKIP_OVERLAY = 0x01,
    SURFACEMGR_TRIPLE_BUFFER = 0x02,
    SURFACEMGR_DISABLE_SOUND = 0x04,
    SURFACEMGR_REQUIRE_SOUND = 0x08,
    SURFACEMGR_EMULATION_ONLY = 0x10,
    SURFACEMGR_DIRECT_OBJECT_MOVEMENT = 0x20,
    SURFACEMGR_CONSUME_ANIMATION_EVENTS = 0x40,
    SURFACEMGR_SOUND_PRIORITY = 0x80,
    SURFACEMGR_SINGLE_FRAME_IMAGE_SETS = 0x100
GZ_ENUM_FLAGS_END(DDrawSurfaceMgrFlags, i32)
GZ_ENUM_FLAGS_OPS(DDrawSurfaceMgrFlags)

class CWap : public CObject {
public:
    inline CImageSet* FindImageSet(LPCTSTR name);
    inline class CImage* FindFrame(LPCTSTR name, i32 index);
    CWap();

    virtual ~CWap() OVERRIDE;
    virtual b32 IsReady();

    virtual b32 Init(HWND hWnd, i32 w, i32 h, ColorDepth bpp, i32 flags);
    virtual void Cleanup();

    CDisplayBuffers* const& GetDisplayBuffers() const {
        return m_displayBuffers;
    }

    class CGameLevel* GetLevel() const {
        return m_level;
    }

    CDynamicMgr* ChildGroup() {
        return m_childGroup;
    }

    CDirectDrawMgr* GetDeviceManager() {
        return m_deviceManager;
    }

    SoundStream* GetSoundStream() {
        return m_soundStream;
    }

    CSoundMgr* SoundRegistry() {
        return m_soundRegistry;
    }

    CImageSetRegistry* GetImageRegistry() {
        return m_imageRegistry;
    }

    CLogicMgr* GetLogicRegistry() {
        return m_logicRegistry;
    }

    CAniMgr* GetAnimationRegistry() {
        return m_animRegistry;
    }

    void ShutdownSound();
    b32 EnsureSoundInitialized();
    b32 SetDimensions(i32 w, i32 h, ColorDepth bpp);

    void SetRestoreHandler(SurfaceRestoreFn handler);

    void SetInitError(WorldInitError err) {
        if (m_lastError == WORLDERR_NONE) {
            m_lastError = err;
        }
    }

    void SetSerializationCallback(WorldSerializationCallback callback) {
        m_serializationCallback = callback;
    }

    b32 DispatchSerializationCallback(
        CArchiver* ar,
        SerialMode mode,
        LogicTypeId typeId,
        void* payload
    );

    b32 SaveSnapshot(
        WorldSerializationCallback callback,
        char* path,
        char* snapshotName,
        LogicTypeId typeId
    );
    b32 LoadSnapshot(WorldSerializationCallback callback, char* path, LogicTypeId typeId);
    b32 LoadSnapshotHeader(
        const char* path,
        CSnapshotHeader* header,
        void* data,
        u32 dataSize,
        i32 unused
    );

    CDisplayBuffers* m_displayBuffers;

    CDynamicMgr* m_childGroup;
    CTransientDrawList* m_transientDrawList;
    CImageSetRegistry* m_imageRegistry;

    CLogicMgr* m_logicRegistry;
    CDDrawPaletteRegistry* m_paletteRegistry;
    CDirectDrawMgr* m_deviceManager;
    SoundStream* m_soundStream;

    class CGameLevel* m_level;
    CSoundMgr* m_soundRegistry;

    CAniMgr* m_animRegistry;

    HWND m_hWnd;
    DDrawSurfaceMgrFlags m_flags;
    GZ_ENUM_STORAGE(WorldInitError, u32) m_lastError;
    WorldSerializationCallback m_serializationCallback;
};

extern void __cdecl SetSurfaceRestoreHandler(SurfaceRestoreFn handler);

#endif // GRUNTZ_DDRAWMGR_CDDRAWSURFACEMGR_H
