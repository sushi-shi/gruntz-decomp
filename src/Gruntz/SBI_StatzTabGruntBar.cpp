#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Enums.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/HealthGlyph.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialCounter.h>
#include <Gruntz/SerialWorkerRefMacros.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/StatusBarTabWidgets.h>
#include <Gruntz/TriggerMgr.h>
#include <Image/CImage.h>
#include <Image/ImageSet.h>
#include <Ints.h>
#include <Io/FileMem.h>

#include <string.h>

// @early-stop
RVA(0x000ea1f0, 0x1fa)
i32 CSBI_StatzTabGruntBar::Initialize(
    CStatusBarMgr* owner,
    CGameWorld* host,
    SbiCommandId cmd,
    StatusBarTab tab,
    RECT rect,
    const char* iconSetName,
    i32 playerIndex,
    i32 unitIndex,
    i32 showSelectionGroup
) {
    CImageSet* iconFrames;

    if (host == NULL) {
        goto fail;
    }
    if (owner == NULL) {
        goto fail;
    }
    CStatusBarItem::Initialize(owner, tab, host);

    m_rect = rect;

    m_cmd = cmd;
    iconFrames = host->FindImageSet(iconSetName);
    m_iconFrames = iconFrames;
    if (iconFrames == NULL) {
        return 0;
    }
    CImage* healthBackground;
    healthBackground = iconFrames->GetAt(0x21);
    m_healthBackgroundImage = healthBackground;
    if (healthBackground == NULL) {
        return 0;
    }
    CImage* toolBackground;
    toolBackground = iconFrames->GetAt(0x22);
    m_toolBackgroundImage = toolBackground;
    if (toolBackground == NULL) {
        return 0;
    }

    CImage* toyBackground;
    if (showSelectionGroup != 0) {
        CImageSet* selectionFrames =
            m_host->FindImageSet("GAME_STATUSBAR_TABZ_STATZTAB_SELECTEDBAR");
        m_selectionFrames = selectionFrames;
        if (selectionFrames == NULL) {
            return 0;
        }
        CImage* groupBackground = m_iconFrames->GetAt(0x23);
        m_groupBackgroundImage = groupBackground;
        if (groupBackground == NULL) {
            return 0;
        }
        toyBackground = m_iconFrames->GetAt(0x22);
    } else {
        CImageSet* selectionFrames =
            m_host->FindImageSet("GAME_STATUSBAR_TABZ_MULTIPLAYERTAB_SELECTEDBAR");
        m_selectionFrames = selectionFrames;
        if (selectionFrames == NULL) {
            return 0;
        }
        toyBackground = m_iconFrames->GetAt(0x23);
    }
    m_toyBackgroundImage = toyBackground;
    if (toyBackground == NULL) {
        goto fail;
    }
    m_playerIndex = playerIndex;
    m_unitIndex = unitIndex;
    m_selectionFrameIndex = -1;
    m_toyIconIndex = -1;
    m_toolIconIndex = -1;
    m_healthIconIndex = -1;
    m_groupMarker = 0;
    m_selectionAnimationClock.Clear();
    UpdateIcons();
    return 1;
fail:
    return 0;
}

RVA(0x000ea470, 0x24)
void CSBI_StatzTabGruntBar::Reset() {
    m_healthIconImage = NULL;
    m_toolIconImage = NULL;
    m_toyIconImage = NULL;
    m_groupIconImage = NULL;
    m_healthBackgroundImage = NULL;
    m_toolBackgroundImage = NULL;
    m_toyBackgroundImage = NULL;
    m_groupBackgroundImage = NULL;
    m_iconFrames = NULL;
    m_selectionFrames = NULL;
    m_selectionImage = NULL;
}

RVA(0x000ea4b0, 0x1c)
i32 CSBI_StatzTabGruntBar::Refresh(i32 deltaMs) {
    if (UpdateIcons()) {
        RequestRedraw();
    }
    return 1;
}

RVA(0x000ea4e0, 0x172)
i32 CSBI_StatzTabGruntBar::Render() {
    CRenderBuffer* backPair = g_gameReg->World()->GetDisplayBuffers()->GetBackBuffer();
    if (m_redrawFrames > 0) {
        m_redrawFrames--;
        m_healthBackgroundImage->RenderFrame(
            backPair,
            m_rect.left + m_healthBackgroundImage->GetAnchorX(),
            m_rect.top + m_healthBackgroundImage->GetAnchorY(),
            0
        );
        m_toolBackgroundImage->RenderFrame(
            backPair,
            m_rect.left + m_toolBackgroundImage->GetAnchorX() + 0x14,
            m_rect.top + m_toolBackgroundImage->GetAnchorY(),
            0
        );
        m_toyBackgroundImage->RenderFrame(
            backPair,
            m_rect.left + m_toyBackgroundImage->GetAnchorX() + 0x28,
            m_rect.top + m_toyBackgroundImage->GetAnchorY(),
            0
        );
        if (m_groupBackgroundImage != NULL) {
            m_groupBackgroundImage->RenderFrame(
                backPair,
                m_rect.left + m_groupBackgroundImage->GetAnchorX() + 0x3c,
                m_rect.top + m_groupBackgroundImage->GetAnchorY(),
                0
            );
        }
        if (m_healthIconImage != NULL) {
            m_healthIconImage->RenderFrame(
                backPair,
                m_rect.left + m_healthBackgroundImage->GetAnchorX() + 1,
                m_rect.top + m_healthBackgroundImage->GetAnchorY(),
                0
            );
        }
        if (m_toolIconImage != NULL) {
            m_toolIconImage->RenderFrame(
                backPair,
                m_rect.left + m_toolBackgroundImage->GetAnchorX() + 0x14,
                m_rect.top + m_toolBackgroundImage->GetAnchorY(),
                0
            );
        }
        i32 toyIconOffsetX = -1;
        if (m_groupBackgroundImage != NULL) {
            toyIconOffsetX = 0;
        }
        if (m_toyIconImage != NULL) {
            m_toyIconImage->RenderFrame(
                backPair,
                m_rect.left + m_toyBackgroundImage->GetAnchorX() + 0x28 + toyIconOffsetX,
                m_rect.top + m_toyBackgroundImage->GetAnchorY(),
                0
            );
        }
        if (m_groupIconImage != NULL) {
            m_groupIconImage->RenderFrame(
                backPair,
                m_rect.left + m_groupBackgroundImage->GetAnchorX() + 0x3b,
                m_rect.top + m_groupBackgroundImage->GetAnchorY(),
                0
            );
        }
    }
    if (m_selectionImage != NULL) {
        m_selectionImage->RenderFrame(
            backPair,
            m_rect.left + m_selectionImage->GetAnchorX(),
            m_rect.top + m_selectionImage->GetAnchorY(),
            0
        );
    }
    return 1;
}

inline b32 CSBI_StatzTabGruntBar::UpdateIconImage(
    CImageSet* const& frames,
    i32 frameIndex,
    i32& previousIndex,
    CImage*& image
) {
    if (previousIndex == frameIndex) {
        return false;
    }
    image = frames->GetAt(frameIndex);
    previousIndex = frameIndex;
    return true;
}

// @early-stop
RVA(0x000ea6c0, 0x237)
i32 CSBI_StatzTabGruntBar::UpdateIcons() {
    i32 iconsChanged = 0;
    i32 playerIndex = m_playerIndex;
    i32 unitIndex = m_unitIndex;
    CTriggerMgr* triggerMgr = g_gameReg->GetTriggerMgr();
    CGrunt* unit = triggerMgr->UnitAt(playerIndex, unitIndex);

    i32 healthIconIndex;
    i32 toolIconIndex;
    i32 groupMarker;
    i32 toyIconIndex;
    i32 selectionFrameIndex;

    if (unit == NULL) {
        healthIconIndex = -1;
        toolIconIndex = -1;
        toyIconIndex = -1;
        groupMarker = 0;
        selectionFrameIndex = -1;
    } else {

        healthIconIndex = HealthGlyphIndex(unit->GetHealth());

        PickupType activePickupType = unit->GetActivePickupType();
        toolIconIndex = -1;
        toyIconIndex = -1;
        groupMarker = 0;

        if (EQUIPPED_TOOL_OF_TERNARY_LE(unit, activePickupType) != PICKUP_NONE) {
            toolIconIndex = IDX(EQUIPPED_TOOL_OF_TERNARY_LE(unit, activePickupType));
            if (toolIconIndex == IDX(PICKUP_BRICK)) {
                toolIconIndex = IDX(unit->GetBrickPickupType()) + 0x11;
            }
        }
        PickupType carriedToyType = unit->GetCarriedToyType();
        if (carriedToyType != PICKUP_NONE) {
            toyIconIndex = IDX(carriedToyType);
        }

        if (m_groupBackgroundImage != NULL) {
            groupMarker = triggerMgr->GetUnitSelectionGroupMarker(playerIndex, unitIndex);
        }

        selectionFrameIndex = m_selectionFrameIndex;
        if (unit->IsSelected() != false) {
            if (m_selectionAnimationClock.Expired()) {
                if (selectionFrameIndex > 0) {
                    selectionFrameIndex++;
                    if (selectionFrameIndex > 0xa) {
                        selectionFrameIndex = 1;
                    }
                } else {
                    selectionFrameIndex = 1;
                }
                m_selectionAnimationClock.Start(0x32);
            }
        } else {
            selectionFrameIndex = -1;
        }
    }

    if (UpdateIconImage(m_iconFrames, healthIconIndex, m_healthIconIndex, m_healthIconImage)) {
        iconsChanged = 1;
    }

    if (UpdateIconImage(m_iconFrames, toolIconIndex, m_toolIconIndex, m_toolIconImage)) {
        iconsChanged = 1;
    }

    if (UpdateIconImage(m_iconFrames, toyIconIndex, m_toyIconIndex, m_toyIconImage)) {
        iconsChanged = 1;
    }

    if (m_groupMarker != groupMarker) {
        if (groupMarker == 0) {

            m_groupIconImage = NULL;
        } else {
            CImageSet* frames = m_iconFrames;
            i32 groupIconIndex = groupMarker + 0x28;
            m_groupIconImage = frames->GetAt(groupIconIndex);
        }
        m_groupMarker = groupMarker;
        iconsChanged = 1;
    }

    if (UpdateIconImage(
            m_selectionFrames,
            selectionFrameIndex,
            m_selectionFrameIndex,
            m_selectionImage
        )) {
        iconsChanged = 1;
    }
    return iconsChanged;
}

RVA(0x000ea990, 0xa72)
i32 CSBI_StatzTabGruntBar::SerializeFields(
    CFileMemBase* s,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload
) {
    if (s == NULL) {
        return 0;
    }
    CGameWorld* reg = g_gameReg->World();
    if (reg == NULL) {
        return 0;
    }

    char buf[SERIAL_NAME_LEN];

    switch (mode) {
        case SERIAL_SAVE: {
            i32 v;

            SERIAL_WRITE_FRAME(s, reg, buf, v, m_healthBackgroundImage);
            SERIAL_WRITE_FRAME(s, reg, buf, v, m_healthIconImage);
            s->Write(&m_healthIconIndex, sizeof(m_healthIconIndex));

            SERIAL_WRITE_FRAME(s, reg, buf, v, m_toolBackgroundImage);
            SERIAL_WRITE_FRAME(s, reg, buf, v, m_toolIconImage);
            s->Write(&m_toolIconIndex, sizeof(m_toolIconIndex));
            SERIAL_WRITE_FRAME(s, reg, buf, v, m_toyBackgroundImage);
            SERIAL_WRITE_FRAME(s, reg, buf, v, m_toyIconImage);
            s->Write(&m_toyIconIndex, sizeof(m_toyIconIndex));
            SERIAL_WRITE_FRAME(s, reg, buf, v, m_groupBackgroundImage);
            SERIAL_WRITE_FRAME(s, reg, buf, v, m_groupIconImage);
            s->Write(&m_groupMarker, sizeof(m_groupMarker));
            SERIAL_WRITE_FRAME(s, reg, buf, v, m_selectionImage);
            s->Write(&m_selectionFrameIndex, sizeof(m_selectionFrameIndex));
            s->Write(&m_playerIndex, sizeof(m_playerIndex));
            s->Write(&m_unitIndex, sizeof(m_unitIndex));

            SERIAL_WRITE_IMAGE_SET(s, buf, m_iconFrames);

            SERIAL_WRITE_IMAGE_SET(s, buf, m_selectionFrames);
            break;
        }

        case SERIAL_LOAD: {
            CObject* out;
            i32 idx;

            GS_IDXREF(m_healthBackgroundImage);
            GS_IDXREF(m_healthIconImage);
            s->Read(&m_healthIconIndex, sizeof(m_healthIconIndex));
            GS_IDXREF(m_toolBackgroundImage);
            GS_IDXREF(m_toolIconImage);
            s->Read(&m_toolIconIndex, sizeof(m_toolIconIndex));
            GS_IDXREF(m_toyBackgroundImage);
            GS_IDXREF(m_toyIconImage);
            s->Read(&m_toyIconIndex, sizeof(m_toyIconIndex));
            GS_IDXREF(m_groupBackgroundImage);
            GS_IDXREF(m_groupIconImage);
            s->Read(&m_groupMarker, sizeof(m_groupMarker));
            GS_IDXREF(m_selectionImage);
            s->Read(&m_selectionFrameIndex, sizeof(m_selectionFrameIndex));
            s->Read(&m_playerIndex, sizeof(m_playerIndex));
            s->Read(&m_unitIndex, sizeof(m_unitIndex));
            GS_NAMEREF(m_iconFrames);
            GS_NAMEREF(m_selectionFrames);
            break;
        }
    }

    return CStatusBarItem::SerializeFields(s, mode, typeId, payload) != 0 ? 1 : 0;
}
