#ifndef GRUNTZ_WAP_WAP_H
#define GRUNTZ_WAP_WAP_H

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
class CPageMgr;
class CTransientDrawList;
class CImageSet;
class CDynamicMgr;
class CImageSetMgr;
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

GZ_ENUM_FLAGS_BEGIN(WapFlags, i32)
    SURFACEMGR_SKIP_OVERLAY = 0x01,
    SURFACEMGR_TRIPLE_BUFFER = 0x02,
    SURFACEMGR_DISABLE_SOUND = 0x04,
    SURFACEMGR_REQUIRE_SOUND = 0x08,
    SURFACEMGR_EMULATION_ONLY = 0x10,
    SURFACEMGR_DIRECT_OBJECT_MOVEMENT = 0x20,
    SURFACEMGR_CONSUME_ANIMATION_EVENTS = 0x40,
    SURFACEMGR_SOUND_PRIORITY = 0x80,
    SURFACEMGR_SINGLE_FRAME_IMAGE_SETS = 0x100
GZ_ENUM_FLAGS_END(WapFlags, i32)
GZ_ENUM_FLAGS_OPS(WapFlags)

class CWap : public CObject {
public:
    inline CImageSet* FindImageSet(LPCTSTR name);
    inline class CImage* FindFrame(LPCTSTR name, i32 index);
    CWap();

    virtual ~CWap() OVERRIDE;
    virtual b32 IsValid();

    virtual b32 Init(HWND hWnd, i32 w, i32 h, ColorDepth bpp, i32 flags);
    virtual void Term();

    CPageMgr* const& GetPageMgr() const {
        return m_pageMgr;
    }

    class CWorldMgr* GetLevel() const {
        return m_level;
    }

    CDynamicMgr* GetDynamicMgr() {
        return m_dynamicMgr;
    }

    CDirectDrawMgr* GetDirectDrawMgr() {
        return m_directDrawMgr;
    }

    SoundStream* GetSoundStream() {
        return m_soundStream;
    }

    CSoundMgr* GetSoundMgr() {
        return m_soundMgr;
    }

    CImageSetMgr* GetImageRegistry() {
        return m_imageRegistry;
    }

    CLogicMgr* GetLogicMgr() {
        return m_logicMgr;
    }

    CAniMgr* GetAniMgr() {
        return m_aniMgr;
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
        const char* path,
        char* snapshotName,
        LogicTypeId typeId
    );
    b32 LoadSnapshot(WorldSerializationCallback callback, const char* path, LogicTypeId typeId);
    b32 LoadSnapshotHeader(
        const char* path,
        CSnapshotHeader* header,
        void* data,
        u32 dataSize,
        i32 unused
    );

    CPageMgr* m_pageMgr;

    CDynamicMgr* m_dynamicMgr;
    CTransientDrawList* m_transientDrawList;
    CImageSetMgr* m_imageRegistry;

    CLogicMgr* m_logicMgr;
    CDDrawPaletteRegistry* m_paletteRegistry;
    CDirectDrawMgr* m_directDrawMgr;
    SoundStream* m_soundStream;

    class CWorldMgr* m_level;
    CSoundMgr* m_soundMgr;

    CAniMgr* m_aniMgr;

    HWND m_hWnd;
    WapFlags m_flags;
    GZ_ENUM_STORAGE(WorldInitError, u32) m_lastError;
    WorldSerializationCallback m_serializationCallback;
};

extern void __cdecl SetSurfaceRestoreHandler(SurfaceRestoreFn handler);

#endif // GRUNTZ_WAP_WAP_H
