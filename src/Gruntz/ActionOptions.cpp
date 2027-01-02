#include <Gruntz/StdAfx.h>

#include <Gruntz/ActionOptions.h>

#include <Enums.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialImageRefMacros.h>
#include <Gruntz/SerialRefMacros.h>
#include <Wap/CImage.h>
#include <Wap/ImageSet.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Wap.h>
#include <Wap/WapFindInline.h>
#include <Wwd/Archiver.h>
#include <Wwd/PageMgr.h>
#include <Wwd/Plane.h>
#include <Wwd/WorldMgr.h>
#include <Wwd/WwdFile.h>

#include <string.h>

RVA(0x00009090, 0x32)
CActionOptions::CActionOptions() {
    m_menuBarImage = NULL;
    m_normChipz = NULL;
    m_highChipz = NULL;
    m_greyChipz = NULL;
    memset(m_buttonFrame, 0, sizeof(m_buttonFrame));
    memset(m_buttonIcon, 0, sizeof(m_buttonIcon));
    memset(m_buttonState, 0, sizeof(m_buttonState));
    m_loaded = false;
}

RVA(0x000090e0, 0x100)
b32 CActionOptions::Init() {
    m_active = false;
    m_menuBarImage = g_pGruntzMgr->World()->FindFrame("GAME_ACTIONOPTIONZMENUBAR", 1);
    if (!m_menuBarImage) {
        return false;
    }

    CImageSet* spr = g_pGruntzMgr->World()->FindImageSet("GAME_INGAMEICONZ_NORMCHIPZ");
    m_normChipz = spr;
    if (!spr) {
        return false;
    }

    spr = g_pGruntzMgr->World()->FindImageSet("GAME_INGAMEICONZ_HIGHCHIPZ");
    m_highChipz = spr;
    if (!spr) {
        return false;
    }

    spr = g_pGruntzMgr->World()->FindImageSet("GAME_INGAMEICONZ_GREYCHIPZ");
    m_greyChipz = spr;
    if (!spr) {
        return false;
    }

    m_loaded = true;
    return true;
}

RVA(0x00009220, 0x8f)
b32 CActionOptions::Init(
    ActionOptionButtonState primaryState,
    ActionOptionButtonState secondaryState,
    i32 x,
    i32 y,
    i32 playerIndex,
    i32 unitIndex
) {
    if (m_active) {
        return false;
    }
    if (x - 0x25 < 0) {
        x = 0x25;
    } else {
        i32 limit = (g_pGruntzMgr->World()->GetLevel()->m_mainPlane)->GetPlanePixelWidth();
        if (x + 0x25 >= limit) {
            x = limit - 0x26;
        }
    }
    i32 ym = y - 0x34;
    i32 yy;
    if (ym - 0x19 >= 0) {
        yy = ym;
    } else {
        yy = y + 0x34;
    }
    m_playerIndex = playerIndex;
    m_unitIndex = unitIndex;
    m_screenX = x;
    m_screenY = yy;
    m_buttonState[0] = primaryState;
    m_buttonState[1] = secondaryState;
    if (Refresh() == false) {
        return false;
    }
    m_active = true;
    return true;
}

RVA(0x000092e0, 0x8)
void CActionOptions::Term() {
    m_loaded = false;
}

RVA(0x00009300, 0x14)
b32 CActionOptions::Update(unsigned long unusedDeltaMs) {
    if (m_active) {
        Refresh();
    }
    return true;
}

RVA(0x00009330, 0x140)
b32 CActionOptions::Refresh() {
    CGrunt* grunt = g_pGruntzMgr->GetGruntMgr()->UnitAt(m_playerIndex, m_unitIndex);
    if (grunt == NULL) {
        m_buttonIcon[1] = PICKUP_NONE;
        m_buttonIcon[0] = PICKUP_NONE;
    } else {
        m_buttonIcon[1] = grunt->GetCarriedToyType();
        if (grunt->GetActivePickupType() >= PICKUP_TOYZ_FIRST) {
            m_buttonState[1] = ACTIONOPTION_DISABLED;
        } else if (m_buttonState[1] == ACTIONOPTION_DISABLED) {
            m_buttonState[1] = ACTIONOPTION_NORMAL;
        }
        PickupType prim = grunt->GetEquippedToolType();
        m_buttonIcon[0] = prim;
        if (prim == PICKUP_NONE) {
            m_buttonIcon[0] = PICKUP_BARE_HANDS_ICON;
        } else if (prim == PICKUP_BRICK) {
            m_buttonIcon[0] = grunt->GetBrickPickupType();
        }
        if (!grunt->CanUseItem()) {
            m_buttonState[0] = ACTIONOPTION_DISABLED;
        } else if (m_buttonState[0] == ACTIONOPTION_DISABLED) {
            m_buttonState[0] = ACTIONOPTION_NORMAL;
        }
    }

    for (i32 i = 0; i < 2; i++) {
        if (m_buttonIcon[i] == PICKUP_NONE) {
            m_buttonState[i] = ACTIONOPTION_HIDDEN;
        } else if (m_buttonState[i] == ACTIONOPTION_HIDDEN) {
            m_buttonState[i] = ACTIONOPTION_NORMAL;
        }
        switch (m_buttonState[i]) {
            case ACTIONOPTION_NORMAL:
                m_buttonFrame[i] = m_normChipz->GetAt(IDX(m_buttonIcon[i]));
                break;
            case ACTIONOPTION_SELECTED:
                m_buttonFrame[i] = m_highChipz->GetAt(IDX(m_buttonIcon[i]));
                break;
            case ACTIONOPTION_DISABLED:
                m_buttonFrame[i] = m_greyChipz->GetAt(IDX(m_buttonIcon[i]));
                break;
            default:
                m_buttonFrame[i] = NULL;
                break;
        }
    }
    return true;
}

RVA(0x000094c0, 0x131)
b32 CActionOptions::Draw() {
    if (!m_active) {
        return true;
    }
    CWorldMgr* level = g_pGruntzMgr->World()->GetLevel();
    LONG sx = m_screenX;
    LONG sy = m_screenY;
    level->WorldToViewport(&sx, &sy);

    CGruntzMgr* game = g_pGruntzMgr;
    CVirtPage* ctx = game->World()->GetPageMgr()->GetBackPage();
    LevelCoordRect r = g_pGruntzMgr->World()->GetLevel()->GetViewportRect();
    m_menuBarImage->RenderFrameClipped(ctx, sx, sy, &r, IDX(SPRITE_STATE_NONE));

    if (m_buttonFrame[0]) {
        r = g_pGruntzMgr->World()->GetLevel()->GetViewportRect();
        m_buttonFrame[0]->RenderFrameClipped(ctx, sx - 0xc, sy + 2, &r, IDX(SPRITE_STATE_NONE));
    }
    if (m_buttonFrame[1]) {
        r = g_pGruntzMgr->World()->GetLevel()->GetViewportRect();
        m_buttonFrame[1]->RenderFrameClipped(ctx, sx + 0x10, sy + 2, &r, IDX(SPRITE_STATE_NONE));
    }
    return true;
}

RVA(0x00009650, 0xcf)
b32 CActionOptions::OnMouseMove(i32 mx, i32 my) {
    if (!m_active) {
        return true;
    }
    CGrunt* unit = g_pGruntzMgr->GetGruntMgr()->UnitAt(m_playerIndex, m_unitIndex);
    if (unit == NULL) {
        return true;
    }

    ActionOptionButtonState* btn = m_buttonState;
    ActionOptionButtonState* p = btn;
    i32 k = 2;
    do {
        if (*p == ACTIONOPTION_SELECTED) {
            *p = ACTIONOPTION_NORMAL;
        }
        ++p;
    } while (--k != 0);

    i32 y0 = m_screenY;
    i32 ylo = y0 - 0xa;
    i32 yhi = y0 + 0xe;
    i32 x0 = m_screenX;
    i32 xlo = x0 - 0x18;

    if (mx < x0 && mx >= xlo && my < yhi && my >= ylo) {
        if (*btn == ACTIONOPTION_NORMAL) {
            *btn = ACTIONOPTION_SELECTED;
        }
        return true;
    }

    i32 xlo2 = x0 + 0x4;
    i32 xhi2 = x0 + 0x1c;
    if (mx < xhi2 && mx >= xlo2 && my < yhi && my >= ylo) {
        if (m_buttonState[1] != ACTIONOPTION_NORMAL) {
            return true;
        }
        m_buttonState[1] = ACTIONOPTION_SELECTED;
        return true;
    }
    return true;
}

RVA(0x00009760, 0x6c)
i32 CActionOptions::GetAction(i32 mx, i32 my) {
    if (!m_active) {
        return ACTIONOPTION_HIT_NONE;
    }
    i32 y0 = m_screenY;
    i32 x0 = m_screenX;
    // Retail bug: these boxes are not where the two icons stand. OnMouseMove has them two pixels
    // lower and the one of the toy four pixels further to the right, so a toy can be lit up and
    // the click does nothing.
    i32 ylo = y0 - 0xc;
    i32 yhi = y0 + 0xc;
    i32 xlo = x0 - 0x18;
    if (mx < x0 && mx >= xlo && my < yhi && my >= ylo
        && m_buttonState[0] != ACTIONOPTION_DISABLED) {
        return ACTIONOPTION_HIT_TOOL;
    }

    if (mx < x0 + 0x18 && mx >= x0 && my < yhi && my >= ylo
        && m_buttonState[1] != ACTIONOPTION_DISABLED) {
        return ACTIONOPTION_HIT_TOY;
    }
    return ACTIONOPTION_HIT_NONE;
}

RVA(0x000097f0, 0x8)
void CActionOptions::TurnOff() {
    m_active = false;
}

RVA(0x00009810, 0x2df)
b32 CActionOptions::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    CGruntzMgr* reg = g_pGruntzMgr;
    if (reg == NULL) {
        return false;
    }
    CWap* mgr = reg->World();
    if (mgr == NULL) {
        return false;
    }

    ar->Write(this, 8);
    ar->Write(&m_screenX, sizeof(m_screenX));
    ar->Write(&m_screenY, sizeof(m_screenY));
    ar->Write(&m_loaded, sizeof(m_loaded));
    ar->Write(&m_active, sizeof(m_active));
    ar->Write(m_buttonState, sizeof(m_buttonState));
    ar->Write(m_buttonIcon, sizeof(m_buttonIcon));

    SERIAL_WRITE_IMAGE_SET_REF(ar, m_normChipz);

    SERIAL_WRITE_IMAGE_SET_REF(ar, m_highChipz);

    SERIAL_WRITE_IMAGE_SET_REF(ar, m_greyChipz);

    SERIAL_WRITE_FRAME_REF(ar, mgr, m_menuBarImage);

    SERIAL_WRITE_FRAME_REF(ar, mgr, m_buttonFrame[0]);

    SERIAL_WRITE_FRAME_REF(ar, mgr, m_buttonFrame[1]);
    return true;
}

RVA(0x00009bb0, 0x367)
b32 CActionOptions::Load(CArchiver* s) {
    if (s == NULL) {
        return false;
    }
    CGruntzMgr* gr = g_pGruntzMgr;
    if (gr == NULL) {
        return false;
    }
    CWap* mgr = gr->World();
    if (mgr == NULL) {
        return false;
    }

    char buf[SERIAL_NAME_LEN];
    i32 idx;

    s->Read(this, 8);
    s->Read(&m_screenX, sizeof(m_screenX));
    s->Read(&m_screenY, sizeof(m_screenY));
    s->Read(&m_loaded, sizeof(m_loaded));
    s->Read(&m_active, sizeof(m_active));
    s->Read(&m_buttonState[0], sizeof(m_buttonState));
    s->Read(&m_buttonIcon[0], sizeof(m_buttonIcon));

    SERIAL_READ_IMAGE_SET(s, mgr, buf, m_normChipz);

    SERIAL_READ_IMAGE_SET(s, mgr, buf, m_highChipz);

    SERIAL_READ_IMAGE_SET(s, mgr, buf, m_greyChipz);

    SERIAL_READ_FRAME(s, mgr, buf, idx, m_menuBarImage);

    SERIAL_READ_FRAME(s, mgr, buf, idx, m_buttonFrame[0]);

    SERIAL_READ_FRAME(s, mgr, buf, idx, m_buttonFrame[1]);

    return true;
}
