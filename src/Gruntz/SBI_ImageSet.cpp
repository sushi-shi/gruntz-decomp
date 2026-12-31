#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SBI_ImageSet.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Globals.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SbiConfig.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRefMacros.h>
#include <Gruntz/Sprite.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <Io/FileMem.h>

RVA(0x000e72f0, 0xc4)
b32 CSBI_ImageSet::SetupImage(
    CStatusBarMgr* owner,
    CGameWorld* world,
    SbiCommandId cmd,
    StatusBarTab tab,
    RECT rc,
    const char* key,
    i32 frameIndex,
    i32 unused
) {
    if (!CStatusBarItem::Setup(owner, world, cmd, tab, rc, key, frameIndex)) {
        return false;
    }
    m_redrawFrames = 0;
    SetEnabled(true);
    if (key == NULL) {
        return false;
    }
    CImageSet* frames = world->FindImageSet(key);
    m_frameSet = frames;
    if (frames == NULL) {
        return false;
    }
    if (frameIndex == SBI_DEFAULT) {
        m_frameIndex = frames->GetMinIndex();
    } else {
        m_frameIndex = frameIndex;
    }
    SetFrame(frames->GetAt(m_frameIndex));
    return true;
}

RVA(0x000e7400, 0x9)
void CSBI_ImageSet::Reset() {
    m_frameSet = NULL;
    SetFrame(NULL);
}

RVA(0x000e7420, 0x8)
b32 CSBI_ImageSet::Refresh(i32) {
    return true;
}

RVA(0x000e7440, 0x5e)
b32 CSBI_ImageSet::Render() {
    if (m_redrawFrames > 0) {
        m_redrawFrames--;
        CImage* image = m_frameSet->GetAt(m_frameIndex);
        SetFrame(image);
        if (image != NULL) {
            image->RenderFrame(
                g_gameReg->World()->GetDisplayBuffers()->GetBackBuffer(),
                m_rect.left + image->GetAnchorX(),
                m_rect.top + image->GetAnchorY(),
                0
            );
        }
    }
    return true;
}

RVA(0x000e74c0, 0x16)
void CSBI_ImageSet::SetFrameIndex(i32 frameIndex) {
    if (frameIndex != SBI_DEFAULT) {
        m_frameIndex = frameIndex;
    }
    m_redrawFrames = SBI_REDRAW_FRAMES;
}

RVA(0x000e74f0, 0x152)
b32 CSBI_ImageSet::SerializeFields(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload
) {
    if (ar == NULL) {
        return false;
    }
    CGameWorld* world = g_gameReg->World();
    if (world == NULL) {
        return false;
    }

    switch (mode) {
        case SERIAL_LOAD:
            ar->Read(&m_frameIndex, sizeof(m_frameIndex));
            SERIAL_READ_IMAGE_SET_REF(ar, world, m_frameSet);
            break;
        case SERIAL_SAVE:
            ar->Write(&m_frameIndex, sizeof(m_frameIndex));
            SERIAL_WRITE_IMAGE_SET_REF(ar, m_frameSet);
            break;
    }

    if (!CSBI_Image::SerializeFields(ar, mode, typeId, payload)) {
        return false;
    }
    return true;
}
