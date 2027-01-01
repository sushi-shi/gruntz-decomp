#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawSurfaceMgr.h>

#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDrawPaletteRegistry.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgrInline.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDrawWorkerList.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/LogicMgr.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Gruntz/AniMgr.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/LevelCollisionInline.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SoundMgr.h>
#include <Io/FileMem.h>
#include <SafeDelete.h>
#include <Wap32/Object.h>
#include <Wap32/WapObj.h>
#include <Wwd/WwdObjMgr.h>

#include <dsound.h>
#include <string.h>

RVA(0x00155840, 0x41)
CWap::CWap() {
    m_displayBuffers = NULL;
    m_childGroup = NULL;
    m_transientDrawList = NULL;
    m_imageRegistry = NULL;
    m_logicRegistry = NULL;
    m_paletteRegistry = NULL;
    m_deviceManager = NULL;
    m_soundStream = NULL;
    m_level = NULL;
    m_soundRegistry = NULL;
    m_animRegistry = NULL;
    m_flags = 0;
    m_lastError = WORLDERR_NONE;
    SetSerializationCallback(NULL);
    g_engineTimeMs = 0;
    g_engineFrameDelta = 0;
}

RVA_COMPGEN(0x00155890, 0x1e, ??_GCWap@@UAEPAXI@Z)
RVA(0x001558b0, 0x46)
CWap::~CWap() {
    Cleanup();
}

RVA(0x00155900, 0x519)
b32 CWap::Init(HWND hWnd, i32 w, i32 h, ColorDepth bpp, i32 flags) {
    m_hWnd = hWnd;
    m_flags = flags;

    m_displayBuffers = new CDisplayBuffers(this);
    m_childGroup = new CDynamicMgr(this);
    m_transientDrawList = new CTransientDrawList(this);
    m_imageRegistry = new CImageSetRegistry(this);
    m_logicRegistry = new CLogicMgr(this);
    m_paletteRegistry = new CDDrawPaletteRegistry(this);
    m_level = new CGameLevel(this, 0, 0);
    m_soundRegistry = new CSoundMgr(this);
    m_animRegistry = new CAniMgr(this);
    m_deviceManager = new CDirectDrawMgr();
    m_soundStream = new SoundStream();

    if (!m_childGroup->IsReady()) {
        SetInitError(WORLDERR_CHILD_GROUP);
        return false;
    }
    if (!m_transientDrawList->IsReady()) {
        SetInitError(WORLDERR_TRANSIENT_DRAW_LIST);
        return false;
    }
    if (!m_imageRegistry->IsReady()) {
        SetInitError(WORLDERR_IMAGE_REGISTRY);
        return false;
    }
    if (!m_logicRegistry->IsReady()) {
        SetInitError(WORLDERR_LOGIC_REGISTRY);
        return false;
    }
    if (!m_paletteRegistry->IsReady()) {
        SetInitError(WORLDERR_PALETTE_REGISTRY);
        return false;
    }
    if (!m_animRegistry->IsReady()) {
        SetInitError(WORLDERR_ANIM_REGISTRY);
        return false;
    }
    if (!m_level->SetViewportSize(w, h)) {
        SetInitError(WORLDERR_LEVEL_EXTENTS);
        return false;
    }
    if (HAS(flags, SURFACEMGR_DIRECT_OBJECT_MOVEMENT)) {
        m_level->AddFlags(4);
    }
    if (!m_displayBuffers->Init(w, h, bpp, flags)) {
        SetInitError(WORLDERR_CREATE_PAGES);
        return false;
    }

    i32 cooperativeLevel = DSSCL_NORMAL;
    if (HAS(flags, SURFACEMGR_SOUND_PRIORITY)) {
        cooperativeLevel = DSSCL_PRIORITY;
    }
    if (!m_soundStream->InitializeDevice(hWnd, cooperativeLevel)) {
        delete m_soundStream;
        m_soundStream = NULL;
        if (HAS(flags, SURFACEMGR_REQUIRE_SOUND)) {
            SetInitError(WORLDERR_SOUND_OUTPUT);
            return false;
        }
    }
    if (m_soundStream != NULL) {
        if (HAS(flags, SURFACEMGR_DISABLE_SOUND)) {
            delete m_soundStream;
            m_soundStream = NULL;
        }
    }
    if (!m_soundRegistry->BindSoundStream(true)) {
        SetInitError(WORLDERR_SOUND_REGISTRY);
        return false;
    }
    return true;
}

RVA(0x00155e20, 0xd1)
void CWap::Cleanup() {
    SAFE_DELETE(m_level);
    SAFE_DELETE(m_soundRegistry);
    SAFE_DELETE(m_soundStream);
    SAFE_DELETE(m_displayBuffers);
    SAFE_DELETE(m_childGroup);
    SAFE_DELETE(m_transientDrawList);
    SAFE_DELETE(m_imageRegistry);
    SAFE_DELETE(m_logicRegistry);
    SAFE_DELETE(m_paletteRegistry);
    SAFE_DELETE(m_animRegistry);
    SAFE_DELETE(m_deviceManager);
    SetSerializationCallback(NULL);
}

RVA(0x00155f00, 0x41)
b32 CWap::IsValid() {
    return m_displayBuffers != NULL && m_childGroup != NULL && m_transientDrawList != NULL
           && m_imageRegistry != NULL && m_logicRegistry != NULL && m_displayBuffers->IsValid()
           && m_level != NULL;
}

RVA(0x00155f50, 0x10)
void CWap::SetRestoreHandler(SurfaceRestoreFn handler) {
    SetSurfaceRestoreHandler(handler);
}

RVA(0x00155f60, 0x56)
b32 CWap::SetDimensions(i32 w, i32 h, ColorDepth bpp) {
    CDDrawFrontSurface* front = m_displayBuffers->GetFrontSurface();
    if (front->GetWidth() != w || front->GetHeight() != h) {
        if (!m_displayBuffers->ResizePages(w, h, bpp)) {
            return false;
        }
        if (m_level != NULL) {
            if (!m_level->SetViewportSizeAndUpdatePlanes(w, h)) {
                return false;
            }
        }
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00155fc0, 0x2e)
void CWap::ShutdownSound() {
    if (m_soundRegistry != NULL) {
        SoundStream* stream = m_soundRegistry->GetSoundStream();
        if (stream != NULL) {
            stream->StopAllStreams();
        }
        m_soundRegistry->ClearCues();
    }
    if (m_soundStream != NULL) {
        m_soundStream->ShutdownStreams();
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00155ff0, 0x22)
b32 CWap::EnsureSoundInitialized() {
    if (m_soundStream != NULL && !m_soundStream->m_initialized) {
        return m_soundStream->InitializeDevice(m_hWnd, DSSCL_NORMAL);
    }
    return true;
}

RVA(0x00156020, 0x505)
b32 CWap::SaveSnapshot(
    WorldSerializationCallback callback,
    char* path,
    char* snapshotName,
    LogicTypeId typeId
) {
    if (path == NULL) {
        return false;
    }
    SetSerializationCallback(callback);

    CFileMem archive;

    if (!archive.SetName(path, 0, 0)) {
        return false;
    }
    if (!archive.Open()) {
        return false;
    }

    CSnapshotHeader header;
    memset(&header, 0, sizeof(header));

    CTime now = CTime::GetCurrentTime();
    header.m_version = 1;
    header.m_month = now.GetMonth();
    header.m_day = now.GetDay();
    header.m_year = now.GetYear();
    strcpy(header.m_name, snapshotName);
    header.m_childCount = ChildGroup()->CountSerializableObjects();
    header.m_objIdCounter = g_wwdObjIdCounter;
    archive.Write(&header, sizeof(header));

    if (!DispatchSerializationCallback(&archive, SERIAL_SNAPSHOT_BEGIN, LOGIC_UNSET, NULL)) {
        return false;
    }
    if (!ChildGroup()->WriteObjectSnapshots(&archive, typeId)) {
        return false;
    }
    if (!DispatchSerializationCallback(&archive, SERIAL_PRESAVE, LOGIC_UNSET, NULL)) {
        return false;
    }
    if (!ChildGroup()->DispatchSerializationToObjects(&archive, SERIAL_PRESAVE, typeId)) {
        return false;
    }
    if (!GetLevel()->Archive(&archive, SERIAL_PRESAVE, LOGIC_UNSET, 0)) {
        return false;
    }
    if (!DispatchSerializationCallback(&archive, SERIAL_SAVE, LOGIC_UNSET, NULL)) {
        return false;
    }
    if (!ChildGroup()->SerializeObjects(&archive, typeId)) {
        return false;
    }
    if (!GetLevel()->Archive(&archive, SERIAL_SAVE, LOGIC_UNSET, 0)) {
        return false;
    }
    if (!DispatchSerializationCallback(&archive, SERIAL_POSTSAVE, LOGIC_UNSET, NULL)) {
        return false;
    }
    if (!ChildGroup()->DispatchSerializationToObjects(&archive, SERIAL_POSTSAVE, typeId)) {
        return false;
    }
    if (!GetLevel()->Archive(&archive, SERIAL_POSTSAVE, LOGIC_UNSET, 0)) {
        return false;
    }

    archive.Ready();
    return true;
}

RVA(0x00156530, 0x557)
b32 CWap::LoadSnapshot(WorldSerializationCallback callback, char* path, LogicTypeId typeId) {
    if (path == NULL) {
        return false;
    }
    SetSerializationCallback(callback);

    CFileMem archive;

    if (!archive.SetName(path, 1, 0)) {
        return false;
    }
    if (!archive.Open()) {
        return false;
    }

    CSnapshotHeader header;
    archive.Read(&header, sizeof(header));

    if (!DispatchSerializationCallback(&archive, SERIAL_RESTORE_BEGIN, typeId, &header)) {
        return false;
    }
    g_wwdObjIdCounter = header.m_objIdCounter;
    ChildGroup()->ClearChildren();
    if (!ChildGroup()->LoadObjects(&archive, header.m_childCount, typeId)) {
        return false;
    }
    if (!DispatchSerializationCallback(&archive, SERIAL_PRELOAD, typeId, &header)) {
        return false;
    }
    if (!ChildGroup()->DispatchSerializationToObjects(&archive, SERIAL_PRELOAD, typeId)) {
        return false;
    }
    if (!GetLevel()->Archive(&archive, SERIAL_PRELOAD, LOGIC_UNSET, 0)) {
        return false;
    }
    if (!DispatchSerializationCallback(&archive, SERIAL_LOAD, typeId, &header)) {
        return false;
    }
    if (!ChildGroup()->DeserializeObjects(&archive, header.m_childCount, typeId)) {
        return false;
    }
    if (!GetLevel()->Archive(&archive, SERIAL_LOAD, LOGIC_UNSET, 0)) {
        return false;
    }
    if (!DispatchSerializationCallback(&archive, SERIAL_POSTLOAD, typeId, &header)) {
        return false;
    }
    if (!ChildGroup()->DispatchSerializationToObjects(&archive, SERIAL_POSTLOAD, typeId)) {
        return false;
    }
    if (!GetLevel()->Archive(&archive, SERIAL_POSTLOAD, LOGIC_UNSET, 0)) {
        return false;
    }

    archive.Ready();
    GetLevel()->DeactivateDistantObjectsOnMainPlane();
    return true;
}

RVA(0x00156a90, 0x3a)
b32 CWap::DispatchSerializationCallback(
    CArchiver* ar,
    SerialMode mode,
    LogicTypeId typeId,
    void* payload
) {
    if (ar == NULL) {
        return false;
    }
    if (m_serializationCallback == NULL) {
        return false;
    }
    if (!m_serializationCallback(this, ar, mode, typeId, payload)) {
        return false;
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00156ad0, 0x1d2)
b32 CWap::LoadSnapshotHeader(
    const char* path,
    CSnapshotHeader* header,
    void* data,
    u32 dataSize,
    i32 unused
) {
    if (path == NULL) {
        return false;
    }
    CFileMem archive;
    if (!archive.SetName(path, 1, 0)) {
        return false;
    }
    if (!archive.Open()) {
        return false;
    }

    // Retail reads into the pointer argument slot, overwriting subsequent arguments.
    archive.Read(&header, sizeof(CSnapshotHeader));
    if (data != NULL && dataSize > 0) {
        archive.Read(data, dataSize);
    }
    archive.Ready();
    return true;
}

RVA_COMPGEN(0x00156d00, 0x1e, ??_GCDDrawPaletteRegistry@@UAEPAXI@Z)
RVA_COMPGEN(0x00156df0, 0x1e, ??_GCImageSetRegistry@@UAEPAXI@Z)
RVA_COMPGEN(0x00156f30, 0x1e, ??_GCTransientDrawList@@UAEPAXI@Z)
RVA_COMPGEN(0x001570b0, 0x1e, ??_GCTransientPixel@@UAEPAXI@Z)
RVA_COMPGEN(0x00157220, 0x1e, ??_GCTransientImage@@UAEPAXI@Z)
RVA_COMPGEN(0x001574b0, 0x1e, ??_GCDisplayBuffers@@UAEPAXI@Z)
RVA_COMPGEN(0x00157550, 0x1e, ??_GCSoundMgr@@UAEPAXI@Z)
RVA_COMPGEN(0x00157610, 0x1e, ??_GCDynamicMgr@@UAEPAXI@Z)
RVA_COMPGEN(0x00157700, 0x1e, ??_GCLogicMgr@@UAEPAXI@Z)
RVA_COMPGEN(0x001577c0, 0x1e, ??_GCAniMgr@@UAEPAXI@Z)
RVA_COMPGEN(0x001578b0, 0x51, ??1CArchiver@@UAE@XZ)
RVA_COMPGEN(0x00157960, 0x1e, ??_GCArchiver@@UAEPAXI@Z)
RVA_COMPGEN(0x00157980, 0x74, ??1CFileMem@@UAE@XZ)
RVA_COMPGEN(0x00157a20, 0x1e, ??_GCFileMem@@UAEPAXI@Z)
