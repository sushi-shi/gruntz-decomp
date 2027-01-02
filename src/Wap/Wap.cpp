#include <Wap/StdAfx.h>

#include <rva.h>

#include <Wap/Wap.h>

#include <DDrawMgr/ddrawmgr.h>
#include <Wwd/DDrawPaletteRegistry.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/LogicMgr.h>
#include <Dsndmgr/SoundStream.h>
#include <Enums.h>
#include <Wap/AniMgr.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Wap/SoundMgr.h>
#include <Wwd/WorldMgr.h>
#include <SafeDelete.h>
#include <Wap/Dynamic.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/WapInline.h>
#include <Wap32/Object.h>
#include <Wap32/WapObj.h>
#include <Wwd/PageMgr.h>
#include <Wwd/TransientDrawList.h>
#include <Wwd/VirtPage.h>
#include <Wwd/Archiver.h>
#include <Wwd/WwdFlags.h>

#include <dsound.h>
#include <string.h>

RVA(0x00155840, 0x41)
CWap::CWap() {
    m_pageMgr = NULL;
    m_dynamicMgr = NULL;
    m_transientDrawList = NULL;
    m_imageRegistry = NULL;
    m_logicMgr = NULL;
    m_paletteRegistry = NULL;
    m_directDrawMgr = NULL;
    m_soundStream = NULL;
    m_level = NULL;
    m_soundMgr = NULL;
    m_aniMgr = NULL;
    m_flags = 0;
    m_lastError = WORLDERR_NONE;
    SetSerializationCallback(NULL);
    g_engineTimeMs = 0;
    g_engineFrameDelta = 0;
}

RVA_COMPGEN(0x00155890, 0x1e, ??_GCWap@@UAEPAXI@Z)
RVA(0x001558b0, 0x46)
CWap::~CWap() {
    Term();
}

RVA(0x00155900, 0x519)
b32 CWap::Init(HWND hWnd, i32 w, i32 h, ColorDepth bpp, i32 flags) {
    m_hWnd = hWnd;
    m_flags = flags;

    m_pageMgr = new CPageMgr(this);
    m_dynamicMgr = new CDynamicMgr(this);
    m_transientDrawList = new CTransientDrawList(this);
    m_imageRegistry = new CImageSetMgr(this);
    m_logicMgr = new CLogicMgr(this);
    m_paletteRegistry = new CDDrawPaletteRegistry(this);
    m_level = new CWorldMgr(this, 0, 0);
    m_soundMgr = new CSoundMgr(this);
    m_aniMgr = new CAniMgr(this);
    m_directDrawMgr = new CDirectDrawMgr();
    m_soundStream = new SoundStream();

    if (!m_dynamicMgr->Init()) {
        SetInitError(WORLDERR_DYNAMIC_MGR);
        return false;
    }
    if (!m_transientDrawList->Init()) {
        SetInitError(WORLDERR_TRANSIENT_DRAW_LIST);
        return false;
    }
    if (!m_imageRegistry->Init()) {
        SetInitError(WORLDERR_IMAGE_REGISTRY);
        return false;
    }
    if (!m_logicMgr->Init()) {
        SetInitError(WORLDERR_LOGIC_MGR);
        return false;
    }
    if (!m_paletteRegistry->Init()) {
        SetInitError(WORLDERR_PALETTE_REGISTRY);
        return false;
    }
    if (!m_aniMgr->Init()) {
        SetInitError(WORLDERR_ANI_MGR);
        return false;
    }
    if (!m_level->SetViewportSize(w, h)) {
        SetInitError(WORLDERR_VIEWPORT_SIZE);
        return false;
    }
    if (HAS(flags, WAP_DIRECT_OBJECT_MOVEMENT)) {
        m_level->AddFlags(IDX(WWD_FLAG_NO_GRAVITY));
    }
    if (!m_pageMgr->Init(w, h, bpp, flags)) {
        SetInitError(WORLDERR_PAGE_MGR);
        return false;
    }

    i32 cooperativeLevel = DSSCL_NORMAL;
    if (HAS(flags, WAP_SOUND_PRIORITY)) {
        cooperativeLevel = DSSCL_PRIORITY;
    }
    if (!m_soundStream->Init(hWnd, cooperativeLevel)) {
        delete m_soundStream;
        m_soundStream = NULL;
        if (HAS(flags, WAP_REQUIRE_SOUND)) {
            SetInitError(WORLDERR_DIRECTSOUND);
            return false;
        }
    }
    if (m_soundStream != NULL) {
        if (HAS(flags, WAP_DISABLE_SOUND)) {
            delete m_soundStream;
            m_soundStream = NULL;
        }
    }
    if (!m_soundMgr->BindSoundStream(true)) {
        SetInitError(WORLDERR_SOUND_MGR);
        return false;
    }
    return true;
}

RVA(0x00155e20, 0xd1)
void CWap::Term() {
    SAFE_DELETE(m_level);
    SAFE_DELETE(m_soundMgr);
    SAFE_DELETE(m_soundStream);
    SAFE_DELETE(m_pageMgr);
    SAFE_DELETE(m_dynamicMgr);
    SAFE_DELETE(m_transientDrawList);
    SAFE_DELETE(m_imageRegistry);
    SAFE_DELETE(m_logicMgr);
    SAFE_DELETE(m_paletteRegistry);
    SAFE_DELETE(m_aniMgr);
    SAFE_DELETE(m_directDrawMgr);
    SetSerializationCallback(NULL);
}

RVA(0x00155f00, 0x41)
b32 CWap::IsValid() {
    return m_pageMgr != NULL && m_dynamicMgr != NULL && m_transientDrawList != NULL
           && m_imageRegistry != NULL && m_logicMgr != NULL && m_pageMgr->IsValid()
           && m_level != NULL;
}

RVA(0x00155f50, 0x10)
void CWap::SetRestoreHandler(SurfaceRestoreFn handler) {
    CDirectDrawMgr::SetSurfaceRestoreHandler(handler);
}

RVA(0x00155f60, 0x56)
b32 CWap::SetDimensions(i32 w, i32 h, ColorDepth bpp) {
    CFrontPage* front = m_pageMgr->GetFrontPage();
    if (front->GetWidth() != w || front->GetHeight() != h) {
        if (!m_pageMgr->ResizePages(w, h, bpp)) {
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
    if (m_soundMgr != NULL) {
        SoundStream* stream = m_soundMgr->GetSoundStream();
        if (stream != NULL) {
            stream->StopAllStreams();
        }
        m_soundMgr->ClearSounds();
    }
    if (m_soundStream != NULL) {
        m_soundStream->Term();
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00155ff0, 0x22)
b32 CWap::EnsureSoundInitialized() {
    if (m_soundStream != NULL && !m_soundStream->m_initialized) {
        return m_soundStream->Init(m_hWnd, DSSCL_NORMAL);
    }
    return true;
}

RVA(0x00156020, 0x505)
b32 CWap::SaveSnapshot(
    WorldSerializationCallback callback,
    const char* path,
    char* snapshotName,
    LogicTypeId typeId
) {
    if (path == NULL) {
        return false;
    }
    SetSerializationCallback(callback);

    CFileArchiver archive;

    if (!archive.SetName(path, ARCHIVER_WRITE, 0)) {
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
    header.m_childCount = GetDynamicMgr()->CountSerializableObjects();
    header.m_objIdCounter = g_wwdObjIdCounter;
    archive.Write(&header, sizeof(header));

    if (!DispatchSerializationCallback(&archive, SERIAL_BEGIN_SAVE, LOGIC_UNSET, NULL)) {
        return false;
    }
    if (!GetDynamicMgr()->WriteObjectSnapshots(&archive, typeId)) {
        return false;
    }
    if (!DispatchSerializationCallback(&archive, SERIAL_PRESAVE, LOGIC_UNSET, NULL)) {
        return false;
    }
    if (!GetDynamicMgr()->DispatchSerializationToObjects(&archive, SERIAL_PRESAVE, typeId)) {
        return false;
    }
    if (!GetLevel()->Archive(&archive, SERIAL_PRESAVE, LOGIC_UNSET, 0)) {
        return false;
    }
    if (!DispatchSerializationCallback(&archive, SERIAL_SAVE, LOGIC_UNSET, NULL)) {
        return false;
    }
    if (!GetDynamicMgr()->SerializeObjects(&archive, typeId)) {
        return false;
    }
    if (!GetLevel()->Archive(&archive, SERIAL_SAVE, LOGIC_UNSET, 0)) {
        return false;
    }
    if (!DispatchSerializationCallback(&archive, SERIAL_POSTSAVE, LOGIC_UNSET, NULL)) {
        return false;
    }
    if (!GetDynamicMgr()->DispatchSerializationToObjects(&archive, SERIAL_POSTSAVE, typeId)) {
        return false;
    }
    if (!GetLevel()->Archive(&archive, SERIAL_POSTSAVE, LOGIC_UNSET, 0)) {
        return false;
    }

    archive.Close();
    return true;
}

RVA(0x00156530, 0x557)
b32 CWap::LoadSnapshot(WorldSerializationCallback callback, const char* path, LogicTypeId typeId) {
    if (path == NULL) {
        return false;
    }
    SetSerializationCallback(callback);

    CFileArchiver archive;

    if (!archive.SetName(path, ARCHIVER_READ, 0)) {
        return false;
    }
    if (!archive.Open()) {
        return false;
    }

    CSnapshotHeader header;
    archive.Read(&header, sizeof(header));

    if (!DispatchSerializationCallback(&archive, SERIAL_BEGIN_LOAD, typeId, &header)) {
        return false;
    }
    g_wwdObjIdCounter = header.m_objIdCounter;
    GetDynamicMgr()->ClearChildren();
    if (!GetDynamicMgr()->LoadObjects(&archive, header.m_childCount, typeId)) {
        return false;
    }
    if (!DispatchSerializationCallback(&archive, SERIAL_PRELOAD, typeId, &header)) {
        return false;
    }
    if (!GetDynamicMgr()->DispatchSerializationToObjects(&archive, SERIAL_PRELOAD, typeId)) {
        return false;
    }
    if (!GetLevel()->Archive(&archive, SERIAL_PRELOAD, LOGIC_UNSET, 0)) {
        return false;
    }
    if (!DispatchSerializationCallback(&archive, SERIAL_LOAD, typeId, &header)) {
        return false;
    }
    if (!GetDynamicMgr()->DeserializeObjects(&archive, header.m_childCount, typeId)) {
        return false;
    }
    if (!GetLevel()->Archive(&archive, SERIAL_LOAD, LOGIC_UNSET, 0)) {
        return false;
    }
    if (!DispatchSerializationCallback(&archive, SERIAL_POSTLOAD, typeId, &header)) {
        return false;
    }
    if (!GetDynamicMgr()->DispatchSerializationToObjects(&archive, SERIAL_POSTLOAD, typeId)) {
        return false;
    }
    if (!GetLevel()->Archive(&archive, SERIAL_POSTLOAD, LOGIC_UNSET, 0)) {
        return false;
    }

    archive.Close();
    GetLevel()->DeactivateObjects();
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
    CFileArchiver archive;
    if (!archive.SetName(path, ARCHIVER_READ, 0)) {
        return false;
    }
    if (!archive.Open()) {
        return false;
    }

    // Retail bug: the header is read over the pointer itself and the arguments behind it, and not
    // into the record the pointer leads to.
    archive.Read(&header, sizeof(CSnapshotHeader));
    if (data != NULL && dataSize > 0) {
        archive.Read(data, dataSize);
    }
    archive.Close();
    return true;
}

RVA_COMPGEN(0x00156d00, 0x1e, ??_GCDDrawPaletteRegistry@@UAEPAXI@Z)
RVA_COMPGEN(0x00156df0, 0x1e, ??_GCImageSetMgr@@UAEPAXI@Z)
RVA_COMPGEN(0x00156f30, 0x1e, ??_GCTransientDrawList@@UAEPAXI@Z)
RVA_COMPGEN(0x001570b0, 0x1e, ??_GCTransientPixel@@UAEPAXI@Z)
RVA_COMPGEN(0x00157220, 0x1e, ??_GCTransientImage@@UAEPAXI@Z)
RVA_COMPGEN(0x001574b0, 0x1e, ??_GCPageMgr@@UAEPAXI@Z)
RVA_COMPGEN(0x00157550, 0x1e, ??_GCSoundMgr@@UAEPAXI@Z)
RVA_COMPGEN(0x00157610, 0x1e, ??_GCDynamicMgr@@UAEPAXI@Z)
RVA_COMPGEN(0x00157700, 0x1e, ??_GCLogicMgr@@UAEPAXI@Z)
RVA_COMPGEN(0x001577c0, 0x1e, ??_GCAniMgr@@UAEPAXI@Z)
RVA_COMPGEN(0x001578b0, 0x51, ??1CArchiver@@UAE@XZ)
RVA_COMPGEN(0x00157960, 0x1e, ??_GCArchiver@@UAEPAXI@Z)
RVA_COMPGEN(0x00157980, 0x74, ??1CFileArchiver@@UAE@XZ)
RVA_COMPGEN(0x00157a20, 0x1e, ??_GCFileArchiver@@UAEPAXI@Z)
