#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SBI_Image.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Enums.h>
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
#include <Gruntz/StatusBarMgr.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <Io/FileMem.h>

#include <string.h>

RVA(0x000e6c80, 0xc3)
b32 CSBI_Image::SetupImage(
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
    SetEnabled(false);
    if (key != NULL) {
        CImage* image = world->FindFrame(key, 1);
        SetFrame(image);
        return image != NULL;
    }
    return false;
}

RVA(0x000e6d90, 0x8)
void CSBI_Image::Reset() {
    SetFrame(NULL);
}

RVA(0x000e6db0, 0x8)
b32 CSBI_Image::Refresh(i32) {
    return true;
}

RVA(0x000e6dd0, 0x45)
b32 CSBI_Image::Render() {
    if (m_redrawFrames > 0) {
        m_redrawFrames--;
        CImage* image = m_frame;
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

RVA(0x000e6e40, 0x17c)
b32 CSBI_Image::SerializeFields(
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
            SERIAL_READ_FRAME_REF(ar, world, m_frame);
            break;
        case SERIAL_SAVE:
            SERIAL_WRITE_FRAME_REF(ar, world, m_frame);
            break;
    }

    if (!CStatusBarItem::SerializeFields(ar, mode, typeId, payload)) {
        return false;
    }
    return true;
}
