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
i32 CWap::Init(HWND hWnd, i32 w, i32 h, ColorDepth bpp, i32 flags) {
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
        return 0;
    }
    if (!m_transientDrawList->IsReady()) {
        SetInitError(WORLDERR_TRANSIENT_DRAW_LIST);
        return 0;
    }
    if (!m_imageRegistry->IsReady()) {
        SetInitError(WORLDERR_IMAGE_REGISTRY);
        return 0;
    }
    if (!m_logicRegistry->IsReady()) {
        SetInitError(WORLDERR_LOGIC_REGISTRY);
        return 0;
    }
    if (!m_paletteRegistry->IsReady()) {
        SetInitError(WORLDERR_PALETTE_REGISTRY);
        return 0;
    }
    if (!m_animRegistry->IsReady()) {
        SetInitError(WORLDERR_ANIM_REGISTRY);
        return 0;
    }
    if (!m_level->SetViewportSize(w, h)) {
        SetInitError(WORLDERR_LEVEL_EXTENTS);
        return 0;
    }
    if (HAS(static_cast<DDrawSurfaceMgrFlags>(flags), SURFACEMGR_DIRECT_OBJECT_MOVEMENT)) {
        m_level->AddFlags(4);
    }
    if (!m_displayBuffers->CreateChildren(w, h, bpp, flags)) {
        SetInitError(WORLDERR_CREATE_PAGES);
        return 0;
    }

    i32 cooperativeLevel = DSSCL_NORMAL;
    if (HAS(static_cast<DDrawSurfaceMgrFlags>(flags), SURFACEMGR_SOUND_PRIORITY)) {
        cooperativeLevel = DSSCL_PRIORITY;
    }
    if (!m_soundStream->InitializeDevice(hWnd, cooperativeLevel)) {
        delete m_soundStream;
        m_soundStream = NULL;
        if (HAS(static_cast<DDrawSurfaceMgrFlags>(flags), SURFACEMGR_REQUIRE_SOUND)) {
            SetInitError(WORLDERR_SOUND_OUTPUT);
            return 0;
        }
    }
    if (m_soundStream != NULL
        && HAS(static_cast<DDrawSurfaceMgrFlags>(flags), SURFACEMGR_DISABLE_SOUND)) {
        delete m_soundStream;
        m_soundStream = NULL;
    }
    if (!m_soundRegistry->BindSoundStream(true)) {
        SetInitError(WORLDERR_SOUND_REGISTRY);
        return 0;
    }
    return 1;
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
b32 CWap::IsReady() {
    CDisplayBuffers* first = m_displayBuffers;

    return first != NULL && ChildGroup() != NULL && m_transientDrawList != NULL
           && m_imageRegistry != NULL && m_logicRegistry != NULL && first->IsValid() != 0
           && m_level != NULL;
}

RVA(0x00155f50, 0x10)
void CWap::SetRestoreHandler(SurfaceRestoreFn handler) {
    SetSurfaceRestoreHandler(handler);
}

RVA(0x00155f60, 0x56)
i32 CWap::SetDimensions(i32 x, i32 y, ColorDepth bpp) {
    CDDrawFrontSurface* child = m_displayBuffers->GetFrontSurface();

    if (child->GetWidth() != x || child->GetHeight() != y) {
        if (m_displayBuffers->ResizePages(x, y, bpp) == BPP_UNSET) {
            return 0;
        }
        if (m_level != NULL) {

            if (m_level->SetViewportSizeAndUpdatePlanes(x, y) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00155fc0, 0x2e)
void CWap::ShutdownSound() {
    if (m_soundRegistry != NULL) {

        SoundStream* inner = m_soundRegistry->GetSoundStream();
        if (inner != NULL) {
            inner->StopAllStreams();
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
i32 CWap::EnsureSoundInitialized() {
    if (m_soundStream != NULL && m_soundStream->m_initialized == false) {
        return m_soundStream->InitializeDevice(m_hWnd, DSSCL_NORMAL);
    }
    return 1;
}

RVA(0x00156020, 0x505)
i32 CWap::SaveSnapshot(
    WorldSerializationCallback callback,
    char* path,
    char* snapshotName,
    LogicTypeId typeId
) {
    if (!path) {
        return 0;
    }
    SetSerializationCallback(callback);

    CFileMem archive;

    if (!archive.SetName(path, 0, 0)) {
        return 0;
    }
    if (!archive.Open()) {
        return 0;
    }

    CSnapshotHeader header;
    memset(&header, 0, sizeof(header));

    CTime now = CTime::GetCurrentTime();
    header.m_version = 1;
    header.m_month = now.GetMonth();
    header.m_day = now.GetDay();
    header.m_year = now.GetYear();
    strcpy(header.m_name, snapshotName);
    header.m_childCount = m_childGroup->CountSerializableObjects();
    header.m_objIdCounter = g_wwdObjIdCounter;
    archive.Write(&header, sizeof(header));

    if (!InvokeSerializationCallback(&archive, SERIAL_SNAPSHOT_BEGIN, LOGIC_UNSET, NULL)) {
        return 0;
    }
    if (!m_childGroup->WriteObjectSnapshots(&archive, typeId)) {
        return 0;
    }
    if (!InvokeSerializationCallback(&archive, SERIAL_PRESAVE, LOGIC_UNSET, NULL)) {
        return 0;
    }
    if (!m_childGroup->DispatchSerializationToObjects(&archive, SERIAL_PRESAVE, typeId)) {
        return 0;
    }
    if (!this->GetLevel()->Archive(&archive, SERIAL_PRESAVE, LOGIC_UNSET, 0)) {
        return 0;
    }
    if (!InvokeSerializationCallback(&archive, SERIAL_SAVE, LOGIC_UNSET, NULL)) {
        return 0;
    }
    if (!m_childGroup->SerializeObjects(&archive, typeId)) {
        return 0;
    }
    if (!this->GetLevel()->Archive(&archive, SERIAL_SAVE, LOGIC_UNSET, 0)) {
        return 0;
    }
    if (!InvokeSerializationCallback(&archive, SERIAL_POSTSAVE, LOGIC_UNSET, NULL)) {
        return 0;
    }
    if (!m_childGroup->DispatchSerializationToObjects(&archive, SERIAL_POSTSAVE, typeId)) {
        return 0;
    }
    if (!this->GetLevel()->Archive(&archive, SERIAL_POSTSAVE, LOGIC_UNSET, 0)) {
        return 0;
    }

    archive.Ready();
    return 1;
}

RVA(0x00156530, 0x557)
i32 CWap::LoadSnapshot(WorldSerializationCallback callback, char* path, LogicTypeId typeId) {
    if (!path) {
        return 0;
    }
    SetSerializationCallback(callback);

    CFileMem archive;

    if (!archive.SetName(path, 1, 0)) {
        return 0;
    }
    if (!archive.Open()) {
        return 0;
    }

    CSnapshotHeader header;
    archive.Read(&header, sizeof(header));

    if (!InvokeSerializationCallback(&archive, SERIAL_RESTORE_BEGIN, typeId, &header)) {
        return 0;
    }
    g_wwdObjIdCounter = header.m_objIdCounter;
    m_childGroup->ClearChildren();
    if (!m_childGroup->LoadObjects(&archive, header.m_childCount, typeId)) {
        return 0;
    }
    if (!InvokeSerializationCallback(&archive, SERIAL_PRELOAD, typeId, &header)) {
        return 0;
    }
    if (!m_childGroup->DispatchSerializationToObjects(&archive, SERIAL_PRELOAD, typeId)) {
        return 0;
    }
    if (!this->GetLevel()->Archive(&archive, SERIAL_PRELOAD, LOGIC_UNSET, 0)) {
        return 0;
    }
    if (!InvokeSerializationCallback(&archive, SERIAL_LOAD, typeId, &header)) {
        return 0;
    }
    if (!m_childGroup->DeserializeObjects(&archive, header.m_childCount, typeId)) {
        return 0;
    }
    if (!this->GetLevel()->Archive(&archive, SERIAL_LOAD, LOGIC_UNSET, 0)) {
        return 0;
    }
    if (!InvokeSerializationCallback(&archive, SERIAL_POSTLOAD, typeId, &header)) {
        return 0;
    }
    if (!m_childGroup->DispatchSerializationToObjects(&archive, SERIAL_POSTLOAD, typeId)) {
        return 0;
    }
    if (!this->GetLevel()->Archive(&archive, SERIAL_POSTLOAD, LOGIC_UNSET, 0)) {
        return 0;
    }

    archive.Ready();
    this->GetLevel()->DeactivateDistantObjectsOnMainPlane();
    return 1;
}

RVA(0x00156a90, 0x3a)
i32 CWap::DispatchSerializationCallback(
    CArchiver* ar,
    SerialMode mode,
    LogicTypeId typeId,
    void* payload
) {
    if (!ar) {
        return 0;
    }
    if (!SerializationCallback()) {
        return 0;
    }
    return SerializationCallback()(this, ar, mode, typeId, payload) != 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00156ad0, 0x1d2)
i32 __stdcall
LoadRecordFile(const char* name, CSnapshotHeader* hdrOut, void* buf, u32 len, i32 unused) {
    if (name == NULL) {
        return 0;
    }
    CFileMem S;
    if (S.SetName(name, 1, 0) == 0) {
        return 0;
    }
    if (S.Open() == 0) {
        return 0;
    }

    // Retail reads into the pointer argument slot, overwriting subsequent arguments.
    S.Read(&hdrOut, sizeof(CSnapshotHeader));
    if (buf != NULL && len > 0) {
        S.Read(buf, len);
    }
    S.Ready();
    return 1;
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
