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
#include <Gruntz/SerialRefMacros.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/StatusBarTabWidgets.h>
#include <Gruntz/TriggerMgr.h>
#include <Image/CImage.h>
#include <Image/ImageSet.h>
#include <Ints.h>
#include <Io/FileMem.h>

GZ_ENUM_CONST_BEGIN(SelectedBarFrame)
    SELECTED_BAR_NONE = -1,
    SELECTED_BAR_FIRST = 1,
    SELECTED_BAR_LAST = 10
GZ_ENUM_CONST_END(SelectedBarFrame)

// @early-stop
RVA(0x000ea1f0, 0x1fa)
b32 CSBI_StatzTabGruntBar::Initialize(
    CStatusBarMgr* owner,
    CGameWorld* world,
    SbiCommandId cmd,
    StatusBarTab tab,
    RECT rc,
    const char* key,
    i32 playerIndex,
    i32 unitIndex,
    b32 showSelectionGroup
) {
    if (!CStatusBarItem::Setup(owner, world, cmd, tab, rc, key, playerIndex)) {
        return false;
    }
    m_redrawFrames = 0;
    SetEnabled(true);
    m_iconFrames = world->FindImageSet(key);
    if (m_iconFrames == NULL) {
        return false;
    }
    m_healthBackgroundImage = m_iconFrames->GetAt(SMALLICON_CELL_LEFT);
    if (m_healthBackgroundImage == NULL) {
        return false;
    }
    m_toolBackgroundImage = m_iconFrames->GetAt(SMALLICON_CELL_MIDDLE);
    if (m_toolBackgroundImage == NULL) {
        return false;
    }

    if (showSelectionGroup) {
        m_selectionFrames = m_world->FindImageSet("GAME_STATUSBAR_TABZ_STATZTAB_SELECTEDBAR");
        if (m_selectionFrames == NULL) {
            return false;
        }
        m_groupBackgroundImage = m_iconFrames->GetAt(SMALLICON_CELL_RIGHT);
        if (m_groupBackgroundImage == NULL) {
            return false;
        }
        m_toyBackgroundImage = m_iconFrames->GetAt(SMALLICON_CELL_MIDDLE);
    } else {
        m_selectionFrames =
            m_world->FindImageSet("GAME_STATUSBAR_TABZ_MULTIPLAYERTAB_SELECTEDBAR");
        if (m_selectionFrames == NULL) {
            return false;
        }
        m_toyBackgroundImage = m_iconFrames->GetAt(SMALLICON_CELL_RIGHT);
    }
    if (m_toyBackgroundImage == NULL) {
        return false;
    }
    m_playerIndex = playerIndex;
    m_unitIndex = unitIndex;
    m_selectionFrameIndex = SELECTED_BAR_NONE;
    m_toyIconIndex = SMALLICON_NONE;
    m_toolIconIndex = SMALLICON_NONE;
    m_healthIconIndex = SMALLICON_NONE;
    m_groupMarker = 0;
    m_selectionAnimationClock.Clear();
    UpdateIcons();
    return true;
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
b32 CSBI_StatzTabGruntBar::Refresh(i32) {
    if (UpdateIcons()) {
        RequestRedraw();
    }
    return true;
}

RVA(0x000ea4e0, 0x172)
b32 CSBI_StatzTabGruntBar::Render() {
    CRenderBuffer* target = g_gameReg->World()->GetDisplayBuffers()->GetBackBuffer();
    if (m_redrawFrames > 0) {
        m_redrawFrames--;
        m_healthBackgroundImage->RenderFrame(
            target,
            m_rect.left + m_healthBackgroundImage->GetAnchorX(),
            m_rect.top + m_healthBackgroundImage->GetAnchorY(),
            0
        );
        m_toolBackgroundImage->RenderFrame(
            target,
            m_rect.left + m_toolBackgroundImage->GetAnchorX() + 20,
            m_rect.top + m_toolBackgroundImage->GetAnchorY(),
            0
        );
        m_toyBackgroundImage->RenderFrame(
            target,
            m_rect.left + m_toyBackgroundImage->GetAnchorX() + 40,
            m_rect.top + m_toyBackgroundImage->GetAnchorY(),
            0
        );
        if (m_groupBackgroundImage != NULL) {
            m_groupBackgroundImage->RenderFrame(
                target,
                m_rect.left + m_groupBackgroundImage->GetAnchorX() + 60,
                m_rect.top + m_groupBackgroundImage->GetAnchorY(),
                0
            );
        }
        if (m_healthIconImage != NULL) {
            m_healthIconImage->RenderFrame(
                target,
                m_rect.left + m_healthBackgroundImage->GetAnchorX() + 1,
                m_rect.top + m_healthBackgroundImage->GetAnchorY(),
                0
            );
        }
        if (m_toolIconImage != NULL) {
            m_toolIconImage->RenderFrame(
                target,
                m_rect.left + m_toolBackgroundImage->GetAnchorX() + 20,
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
                target,
                m_rect.left + m_toyBackgroundImage->GetAnchorX() + 40 + toyIconOffsetX,
                m_rect.top + m_toyBackgroundImage->GetAnchorY(),
                0
            );
        }
        if (m_groupIconImage != NULL) {
            m_groupIconImage->RenderFrame(
                target,
                m_rect.left + m_groupBackgroundImage->GetAnchorX() + 59,
                m_rect.top + m_groupBackgroundImage->GetAnchorY(),
                0
            );
        }
    }
    if (m_selectionImage != NULL) {
        m_selectionImage->RenderFrame(
            target,
            m_rect.left + m_selectionImage->GetAnchorX(),
            m_rect.top + m_selectionImage->GetAnchorY(),
            0
        );
    }
    return true;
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

RVA(0x000ea6c0, 0x237)
b32 CSBI_StatzTabGruntBar::UpdateIcons() {
    b32 iconsChanged = false;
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
        healthIconIndex = SMALLICON_NONE;
        toolIconIndex = SMALLICON_NONE;
        toyIconIndex = SMALLICON_NONE;
        groupMarker = 0;
        selectionFrameIndex = SELECTED_BAR_NONE;
    } else {
        healthIconIndex = HealthIconFrame(unit->GetHealth());
        toolIconIndex = SMALLICON_NONE;
        toyIconIndex = SMALLICON_NONE;
        groupMarker = 0;

        if (EQUIPPED_TOOL_TERNARY_LE(unit) != PICKUP_NONE) {
            toolIconIndex = IDX(unit->GetActivePickupType());
            if (unit->GetActivePickupType() > PICKUP_EQUIPPABLE_LAST) {
                toolIconIndex = IDX(unit->GetSavedToolType());
            }
            if (toolIconIndex == IDX(PICKUP_BRICK)) {
                toolIconIndex = IDX(unit->GetBrickPickupType()) - IDX(PICKUP_BRICKZ_FIRST)
                                + SMALLICON_BRICKZ_FIRST;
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
        if (unit->IsSelected()) {
            if (m_selectionAnimationClock.Expired()) {
                if (selectionFrameIndex > 0) {
                    selectionFrameIndex++;
                    if (selectionFrameIndex > SELECTED_BAR_LAST) {
                        selectionFrameIndex = SELECTED_BAR_FIRST;
                    }
                } else {
                    selectionFrameIndex = SELECTED_BAR_FIRST;
                }
                m_selectionAnimationClock.Start(50);
            }
        } else {
            selectionFrameIndex = SELECTED_BAR_NONE;
        }
    }

    if (UpdateIconImage(m_iconFrames, healthIconIndex, m_healthIconIndex, m_healthIconImage)) {
        iconsChanged = true;
    }

    if (UpdateIconImage(m_iconFrames, toolIconIndex, m_toolIconIndex, m_toolIconImage)) {
        iconsChanged = true;
    }

    if (UpdateIconImage(m_iconFrames, toyIconIndex, m_toyIconIndex, m_toyIconImage)) {
        iconsChanged = true;
    }

    if (m_groupMarker != groupMarker) {
        if (groupMarker == 0) {
            m_groupIconImage = NULL;
        } else {
            m_groupIconImage = m_iconFrames->GetAt(groupMarker + SMALLICON_GROUP_BASE);
        }
        m_groupMarker = groupMarker;
        iconsChanged = true;
    }

    if (UpdateIconImage(
            m_selectionFrames,
            selectionFrameIndex,
            m_selectionFrameIndex,
            m_selectionImage
        )) {
        iconsChanged = true;
    }
    return iconsChanged;
}

RVA(0x000ea990, 0xa72)
b32 CSBI_StatzTabGruntBar::SerializeFields(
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
            SERIAL_WRITE_FRAME_REF(ar, world, m_healthBackgroundImage);
            SERIAL_WRITE_FRAME_REF(ar, world, m_healthIconImage);
            ar->Write(&m_healthIconIndex, sizeof(m_healthIconIndex));
            SERIAL_WRITE_FRAME_REF(ar, world, m_toolBackgroundImage);
            SERIAL_WRITE_FRAME_REF(ar, world, m_toolIconImage);
            ar->Write(&m_toolIconIndex, sizeof(m_toolIconIndex));
            SERIAL_WRITE_FRAME_REF(ar, world, m_toyBackgroundImage);
            SERIAL_WRITE_FRAME_REF(ar, world, m_toyIconImage);
            ar->Write(&m_toyIconIndex, sizeof(m_toyIconIndex));
            SERIAL_WRITE_FRAME_REF(ar, world, m_groupBackgroundImage);
            SERIAL_WRITE_FRAME_REF(ar, world, m_groupIconImage);
            ar->Write(&m_groupMarker, sizeof(m_groupMarker));
            SERIAL_WRITE_FRAME_REF(ar, world, m_selectionImage);
            ar->Write(&m_selectionFrameIndex, sizeof(m_selectionFrameIndex));
            ar->Write(&m_playerIndex, sizeof(m_playerIndex));
            ar->Write(&m_unitIndex, sizeof(m_unitIndex));
            SERIAL_WRITE_IMAGE_SET_REF(ar, m_iconFrames);
            SERIAL_WRITE_IMAGE_SET_REF(ar, m_selectionFrames);
            break;
        case SERIAL_LOAD:
            SERIAL_READ_FRAME_REF(ar, world, m_healthBackgroundImage);
            SERIAL_READ_FRAME_REF(ar, world, m_healthIconImage);
            ar->Read(&m_healthIconIndex, sizeof(m_healthIconIndex));
            SERIAL_READ_FRAME_REF(ar, world, m_toolBackgroundImage);
            SERIAL_READ_FRAME_REF(ar, world, m_toolIconImage);
            ar->Read(&m_toolIconIndex, sizeof(m_toolIconIndex));
            SERIAL_READ_FRAME_REF(ar, world, m_toyBackgroundImage);
            SERIAL_READ_FRAME_REF(ar, world, m_toyIconImage);
            ar->Read(&m_toyIconIndex, sizeof(m_toyIconIndex));
            SERIAL_READ_FRAME_REF(ar, world, m_groupBackgroundImage);
            SERIAL_READ_FRAME_REF(ar, world, m_groupIconImage);
            ar->Read(&m_groupMarker, sizeof(m_groupMarker));
            SERIAL_READ_FRAME_REF(ar, world, m_selectionImage);
            ar->Read(&m_selectionFrameIndex, sizeof(m_selectionFrameIndex));
            ar->Read(&m_playerIndex, sizeof(m_playerIndex));
            ar->Read(&m_unitIndex, sizeof(m_unitIndex));
            SERIAL_READ_IMAGE_SET_REF(ar, world, m_iconFrames);
            SERIAL_READ_IMAGE_SET_REF(ar, world, m_selectionFrames);
            break;
    }

    if (!CStatusBarItem::SerializeFields(ar, mode, typeId, payload)) {
        return false;
    }
    return true;
}
