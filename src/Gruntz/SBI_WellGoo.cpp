#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDSurface.h>
#include <Enums.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntPaletteTable.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRefMacros.h>
#include <Gruntz/StatusBarTabWidgets.h>
#include <Ints.h>
#include <Wap/CImage.h>
#include <Wap/CImageShade.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Wap.h>
#include <Wap/WapFindInline.h>
#include <Wwd/Archiver.h>

GZ_ENUM_CONST_BEGIN(WellGooFrame)
    WELL_GOO_FRAME_BOTTOM = 2,
    WELL_GOO_FRAME_TOP = 3,
    WELL_GOO_FRAME_FILL = 4
GZ_ENUM_CONST_END(WellGooFrame)

RVA(0x000e6020, 0x288)
b32 CSBI_WellGoo::Init(
    CGruntzStatusBar* owner,
    CWap* world,
    i32 cmd,
    i32 tab,
    CRect rc,
    const char* key,
    i32 fillPercent
) {
    if (!CStatusBarItem::Init(owner, world, cmd, tab, rc, key, fillPercent)) {
        return false;
    }
    m_redrawFrames = 0;
    SetEnabled(true);
    m_fillPercent = fillPercent;
    m_fillDestRect.left = m_rect.left;
    m_fillDestRect.right = m_rect.right + 1;
    m_fillDestRect.bottom = m_rect.bottom + 1;
    if (key == NULL) {
        return false;
    }
    m_fillSurface = g_pGruntzMgr->World()
                        ->GetDirectDrawMgr()
                        ->CreateOffscreenSurface(20, 5, BPP_RGB_16, 0, COLORKEY_NONE);
    if (m_fillSurface == NULL) {
        return false;
    }
    i32 colorIndex = IDX(g_pGruntzMgr->GetPlayer(g_curPlayer).GetColor());
    CShadeTable* shadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(colorIndex, false);
    if (shadeTable == NULL) {
        shadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), false);
    }

    SetFrame(m_world->FindFrame(key, WELL_GOO_FRAME_FILL));
    if (m_frame == NULL) {
        return false;
    }
    SetImageShadeMode(m_frame, SHADE_PAL_16);
    SetImageShadeTable(m_frame, shadeTable);
    m_fillBlitter = m_frame->GetShadeBlitter();
    if (m_fillBlitter == NULL) {
        return false;
    }

    m_bottomImage = m_world->FindFrame(key, WELL_GOO_FRAME_BOTTOM);
    if (m_bottomImage == NULL) {
        return false;
    }
    SetImageShadeMode(m_bottomImage, SHADE_PAL_16);
    SetImageShadeTable(m_bottomImage, shadeTable);

    m_topImage = m_world->FindFrame(key, WELL_GOO_FRAME_TOP);
    if (m_topImage != NULL) {
        SetImageShadeMode(m_topImage, SHADE_PAL_16);
        SetImageShadeTable(m_topImage, shadeTable);

        ::SetRect(&rc, 0, 0, m_frame->GetWidth() - 1, m_frame->GetHeight() - 1);
        m_fillSourceRect = rc;

        m_centerX = m_rect.left + ((m_rect.right - m_rect.left) >> 1) + 1;
        return true;
    }
    return false;
}

RVA(0x000e6360, 0x8)
b32 CSBI_WellGoo::Update(unsigned long) {
    return true;
}

RVA(0x000e6380, 0xf9)
b32 CSBI_WellGoo::Draw() {
    if (m_redrawFrames <= 0) {
        return true;
    }
    m_redrawFrames--;
    if (m_fillPercent == GRUNT_WELL_EMPTY) {
        return true;
    }

    CVirtPage* target = g_pGruntzMgr->World()->GetPageMgr()->GetBackPage();
    m_bottomImage->RenderFrame(target, m_centerX, m_rect.bottom + 3, IDX(SPRITE_STATE_NONE));

    double fillHeight =
        static_cast<float>(m_rect.bottom - m_rect.top) * m_fillPercent * 0.01f - 3.0f;
    if (fillHeight <= 1.0) {
        fillHeight = 1.0;
    }
    m_fillDestRect.top = static_cast<i32>(m_rect.bottom - fillHeight);

    m_fillBlitter->Blit(&m_fillSourceRect, m_fillSurface, &m_fillSourceRect, false, false);

    m_fillSourceRect.right++;
    m_fillSourceRect.bottom++;
    target->GetSurface()
        ->BltEx(&m_fillDestRect, m_fillSurface, &m_fillSourceRect, DDBLT_WAIT, NULL);
    m_fillSourceRect.right--;
    m_fillSourceRect.bottom--;

    m_topImage->RenderFrame(target, m_centerX, m_fillDestRect.top - 2, IDX(SPRITE_STATE_NONE));
    return true;
}

RVA(0x000e64c0, 0x3e7)
b32 CSBI_WellGoo::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return false;
    }
    CWap* world = g_pGruntzMgr->World();
    if (world == NULL) {
        return false;
    }

    if (!CSBI_Image::Archive(ar, mode, typeId, payload)) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_fillPercent, sizeof(m_fillPercent));
            ar->Write(&m_centerX, sizeof(m_centerX));
            ar->Write(&m_fillSourceRect, sizeof(m_fillSourceRect));
            ar->Write(&m_fillDestRect, sizeof(m_fillDestRect));
            SERIAL_WRITE_FRAME_REF(ar, world, m_topImage);
            SERIAL_WRITE_FRAME_REF(ar, world, m_bottomImage);
            return true;
        case SERIAL_LOAD:
            ar->Read(&m_fillPercent, sizeof(m_fillPercent));
            ar->Read(&m_centerX, sizeof(m_centerX));
            ar->Read(&m_fillSourceRect, sizeof(m_fillSourceRect));
            ar->Read(&m_fillDestRect, sizeof(m_fillDestRect));
            SERIAL_READ_FRAME_REF(ar, world, m_topImage);
            SERIAL_READ_FRAME_REF(ar, world, m_bottomImage);
            return true;
        case SERIAL_POSTLOAD: {
            // Retail bug: Init has made a surface already, and it is lost here without being
            // removed.
            m_fillSurface = g_pGruntzMgr->World()
                                ->GetDirectDrawMgr()
                                ->CreateOffscreenSurface(20, 5, BPP_RGB_16, 0, COLORKEY_NONE);
            if (m_fillSurface == NULL) {
                return false;
            }
            i32 colorIndex = IDX(g_pGruntzMgr->GetPlayer(g_curPlayer).GetColor());
            CShadeTable* shadeTable =
                g_pGruntzMgr->GruntPalettes()->GetShadeTable(colorIndex, false);
            if (shadeTable == NULL) {
                shadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), false);
            }
            SetImageShadeMode(m_frame, SHADE_PAL_16);
            SetImageShadeTable(m_frame, shadeTable);
            SetImageShadeMode(m_bottomImage, SHADE_PAL_16);
            SetImageShadeTable(m_bottomImage, shadeTable);
            SetImageShadeMode(m_topImage, SHADE_PAL_16);
            SetImageShadeTable(m_topImage, shadeTable);
            break;
        }
    }
    return true;
}
