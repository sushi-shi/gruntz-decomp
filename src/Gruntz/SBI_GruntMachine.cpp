#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/ColorTint.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SbiConfig.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRefMacros.h>
#include <Gruntz/StatusBarItem.h>
#include <Gruntz/StatusBarTabWidgets.h>
#include <Ints.h>
#include <Wap/CImage.h>
#include <Wap/ImageSet.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Wap.h>
#include <Wap/WapFindInline.h>
#include <Wwd/Archiver.h>
#include <Wwd/PageMgr.h>

RVA(0x000e8a70, 0x18c)
b32 CSBI_GruntMachine::Init(
    CGruntzStatusBar* owner,
    CWap* world,
    i32 cmd,
    i32 tab,
    CRect rc,
    const char* key,
    i32 leftFrameIndex,
    i32 rightFrameIndex
) {
    if (!CStatusBarItem::Init(owner, world, cmd, tab, rc, key, leftFrameIndex)) {
        return false;
    }
    m_redrawFrames = 0;
    SetEnabled(true);
    m_backgroundImage = m_world->FindFrame("GAME_STATUSBAR_TABZ_RESOURCETAB_MACHINEBACKGROUND", 1);
    if (m_backgroundImage == NULL) {
        return false;
    }
    m_machineFrames = m_world->GetImageRegistry()->FindImageSet(key);
    if (m_machineFrames == NULL) {
        return false;
    }
    m_leftFrameIndex = leftFrameIndex;
    m_rightFrameIndex = rightFrameIndex;
    m_leftFrame = m_machineFrames->GetAt(leftFrameIndex);
    if (m_leftFrame == NULL) {
        return false;
    }
    CShadeTable* shadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(
        IDX(g_pGruntzMgr->GetPlayer(g_curPlayer).GetColor()),
        false
    );
    if (shadeTable == NULL) {
        shadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), false);
    }
    m_machineFrames->SetAllShadeModes(SHADE_PAL_16);
    m_machineFrames->SetAllShadeTables(shadeTable);
    m_rightFrame = m_machineFrames->GetAt(m_rightFrameIndex);
    return m_rightFrame != NULL;
}

RVA(0x000e8c70, 0xc)
void CSBI_GruntMachine::Term() {
    m_leftFrame = NULL;
    m_rightFrame = NULL;
    m_machineFrames = NULL;
}

RVA(0x000e8c90, 0x8)
b32 CSBI_GruntMachine::Update(unsigned long) {
    return true;
}

RVA(0x000e8cb0, 0xc4)
b32 CSBI_GruntMachine::Draw() {
    if (m_redrawFrames > 0) {
        m_redrawFrames--;
        m_leftFrame = m_machineFrames->GetAt(m_leftFrameIndex);
        m_rightFrame = m_machineFrames->GetAt(m_rightFrameIndex);

        CVirtPage* target = g_pGruntzMgr->World()->GetPageMgr()->GetBackPage();

        CImage* image = m_backgroundImage;
        if (image != NULL) {
            image->RenderFrame(
                target,
                m_rect.left + image->GetAnchorX(),
                m_rect.top + image->GetAnchorY(),
                IDX(SPRITE_STATE_NONE)
            );
        }
        image = m_rightFrame;
        if (image != NULL) {
            image->RenderFrame(
                target,
                m_rect.left + image->GetAnchorX() + 44,
                m_rect.top + image->GetAnchorY(),
                IDX(SPRITE_STATE_NONE)
            );
        }
        image = m_leftFrame;
        if (image != NULL) {
            image->RenderFrame(
                target,
                m_rect.left + image->GetAnchorX(),
                m_rect.top + image->GetAnchorY(),
                IDX(SPRITE_STATE_NONE)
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
b32 CSBI_GruntMachine::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return false;
    }
    CWap* world = g_pGruntzMgr->World();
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

    if (!CStatusBarItem::Archive(ar, mode, typeId, payload)) {
        return false;
    }
    return true;
}
