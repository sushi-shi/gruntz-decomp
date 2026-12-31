#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/CurPlayer.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SbiConfig.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRefMacros.h>
#include <Gruntz/StatusBarItem.h>
#include <Gruntz/StatusBarTabWidgets.h>
#include <Image/CImage.h>
#include <Image/ImageSet.h>
#include <Ints.h>
#include <Io/FileMem.h>

// @early-stop
RVA(0x000e8a70, 0x18c)
b32 CSBI_GruntMachine::Initialize(
    CStatusBarMgr* owner,
    CGameWorld* world,
    SbiCommandId cmd,
    StatusBarTab tab,
    RECT rc,
    const char* key,
    i32 leftFrameIndex,
    i32 rightFrameIndex
) {
    if (!CStatusBarItem::Setup(owner, world, cmd, tab, rc, key, leftFrameIndex)) {
        return false;
    }
    m_redrawFrames = 0;
    SetEnabled(true);
    m_backgroundImage = world->FindFrame("GAME_STATUSBAR_TABZ_RESOURCETAB_MACHINEBACKGROUND", 1);
    if (m_backgroundImage == NULL) {
        return false;
    }
    m_machineFrames = m_world->FindImageSet(key);
    if (m_machineFrames == NULL) {
        return false;
    }
    m_leftFrameIndex = leftFrameIndex;
    m_rightFrameIndex = rightFrameIndex;
    m_leftFrame = m_machineFrames->GetAt(leftFrameIndex);
    if (m_leftFrame == NULL) {
        return false;
    }
    CShadeTable* shadeTable = g_gameReg->GruntPalettes()->GetShadeTable(
        IDX(g_gameReg->GetPlayer(g_curPlayer).GetColor()),
        0
    );
    if (shadeTable == NULL) {
        shadeTable = g_gameReg->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), 0);
    }
    m_machineFrames->SetAllShadeModes(SHADE_PAL_16);
    m_machineFrames->SetAllShadeTables(shadeTable);
    m_rightFrame = m_machineFrames->GetAt(m_rightFrameIndex);
    return m_rightFrame != NULL;
}

RVA(0x000e8c70, 0xc)
void CSBI_GruntMachine::Reset() {
    m_leftFrame = NULL;
    m_rightFrame = NULL;
    m_machineFrames = NULL;
}

RVA(0x000e8c90, 0x8)
b32 CSBI_GruntMachine::Refresh(i32) {
    return true;
}

RVA(0x000e8cb0, 0xc4)
b32 CSBI_GruntMachine::Render() {
    if (m_redrawFrames > 0) {
        m_redrawFrames--;
        m_leftFrame = m_machineFrames->GetAt(m_leftFrameIndex);
        m_rightFrame = m_machineFrames->GetAt(m_rightFrameIndex);

        CRenderBuffer* target = g_gameReg->World()->GetDisplayBuffers()->GetBackBuffer();

        CImage* image = m_backgroundImage;
        if (image != NULL) {
            image->RenderFrame(
                target,
                m_rect.left + image->GetAnchorX(),
                m_rect.top + image->GetAnchorY(),
                0
            );
        }
        image = m_rightFrame;
        if (image != NULL) {
            image->RenderFrame(
                target,
                m_rect.left + image->GetAnchorX() + 44,
                m_rect.top + image->GetAnchorY(),
                0
            );
        }
        image = m_leftFrame;
        if (image != NULL) {
            image->RenderFrame(
                target,
                m_rect.left + image->GetAnchorX(),
                m_rect.top + image->GetAnchorY(),
                0
            );
        }
    }
    return true;
}

RVA(0x000e8dc0, 0x22)
void CSBI_GruntMachine::SetFrames(i32 leftFrameIndex, i32 rightFrameIndex) {
    if (leftFrameIndex != SBI_DEFAULT) {
        m_leftFrameIndex = leftFrameIndex;
    }
    if (rightFrameIndex != SBI_DEFAULT) {
        m_rightFrameIndex = rightFrameIndex;
    }
    m_redrawFrames = SBI_REDRAW_FRAMES;
}

RVA(0x000e8e00, 0x41a)
b32 CSBI_GruntMachine::SerializeFields(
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
        case SERIAL_SAVE:
            SERIAL_WRITE_IMAGE_SET_REF(ar, m_machineFrames);
            ar->Write(&m_leftFrameIndex, sizeof(m_leftFrameIndex));
            SERIAL_WRITE_FRAME_REF(ar, world, m_leftFrame);
            ar->Write(&m_rightFrameIndex, sizeof(m_rightFrameIndex));
            SERIAL_WRITE_FRAME_REF(ar, world, m_rightFrame);
            SERIAL_WRITE_FRAME_REF(ar, world, m_backgroundImage);
            break;
        case SERIAL_LOAD:
            SERIAL_READ_IMAGE_SET_REF(ar, world, m_machineFrames);
            ar->Read(&m_leftFrameIndex, sizeof(m_leftFrameIndex));
            SERIAL_READ_FRAME_REF(ar, world, m_leftFrame);
            ar->Read(&m_rightFrameIndex, sizeof(m_rightFrameIndex));
            SERIAL_READ_FRAME_REF(ar, world, m_rightFrame);
            SERIAL_READ_FRAME_REF(ar, world, m_backgroundImage);
            break;
    }

    if (!CStatusBarItem::SerializeFields(ar, mode, typeId, payload)) {
        return false;
    }
    return true;
}
