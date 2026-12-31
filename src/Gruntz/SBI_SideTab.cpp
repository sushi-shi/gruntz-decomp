#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SBI_SideTab.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/HealthGlyph.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SBI_ImageSetAni.h>
#include <Gruntz/SbiConfig.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRefMacros.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/StatusBarItem.h>
#include <Gruntz/StatusBarMgr.h>
#include <Gruntz/TriggerMgr.h>
#include <Image/CImage.h>
#include <Image/ImageSet.h>
#include <Ints.h>
#include <Io/FileMem.h>

RVA(0x000e9600, 0x18c)
b32 CSBI_SideTab::Initialize(
    CStatusBarMgr* owner,
    CGameWorld* world,
    SbiCommandId cmd,
    StatusBarTab tab,
    RECT rc,
    const char* key,
    i32 playerIndex,
    i32 unitIndex,
    StatusSampleMode sampleMode,
    b32 onLeft
) {
    if (!CStatusBarItem::Setup(owner, world, cmd, tab, rc, key, playerIndex)) {
        return false;
    }
    m_redrawFrames = 0;
    if (sampleMode != STATUS_SAMPLE_NONE) {
        SetEnabled(true);
    } else {
        SetEnabled(false);
    }
    m_playerIndex = playerIndex;
    m_unitIndex = unitIndex;
    m_onLeft = onLeft;

    if (onLeft) {
        m_backgroundImage =
            g_gameReg->World()->FindFrame("GAME_STATUSBAR_TABZ_STATZTAB_TABONLEFT", 1);
        m_drawPosition.m_x = owner->GetBarRect()->left - (rc.right - rc.left) / 2;
        m_iconOffsetX = 1;
    } else {
        m_backgroundImage =
            g_gameReg->World()->FindFrame("GAME_STATUSBAR_TABZ_STATZTAB_TABONRIGHT", 1);
        m_drawPosition.m_x = (rc.right - rc.left) / 2 + owner->GetBarRect()->right;
        m_iconOffsetX = -1;
    }
    m_drawPosition.m_y = unitIndex * 18 + 209;
    if (m_backgroundImage == NULL) {
        return false;
    }
    m_sampleMode = sampleMode;
    m_iconIndex = SMALLICON_NONE;
    m_hasSample = UpdateSampleIcon();
    return true;
}

RVA(0x000e9800, 0x9)
void CSBI_SideTab::Reset() {
    m_backgroundImage = NULL;
    m_iconImage = NULL;
}

RVA(0x000e9820, 0x11)
b32 CSBI_SideTab::Refresh(i32) {
    m_hasSample = UpdateSampleIcon();
    return false;
}

RVA(0x000e9850, 0x111)
b32 CSBI_SideTab::UpdateSampleIcon() {
    if (m_sampleMode == STATUS_SAMPLE_NONE) {
        return false;
    }
    CGrunt* unit = g_gameReg->GetTriggerMgr()->UnitAt(m_playerIndex, m_unitIndex);
    if (unit == NULL) {
        m_owner->ClearUnitSample(m_unitIndex);
        return false;
    }
    i32 iconIndex;
    if (m_sampleMode == STATUS_SAMPLE_TOOL) {
        iconIndex = IDX(EQUIPPED_TOOL_TERNARY_LE(unit));
        if (iconIndex == IDX(PICKUP_NONE)) {
            m_sampleMode = STATUS_SAMPLE_HEALTH;
        }
    } else if (m_sampleMode == STATUS_SAMPLE_TOY) {
        iconIndex = IDX(unit->GetCarriedToyType());
        if (iconIndex == IDX(PICKUP_NONE)) {
            m_sampleMode = STATUS_SAMPLE_HEALTH;
        }
    }
    if (m_sampleMode == STATUS_SAMPLE_HEALTH) {
        iconIndex = HealthIconFrame(unit->GetHealth());
    }
    if (m_iconIndex == iconIndex) {
        return true;
    }
    m_iconImage =
        g_gameReg->World()->FindFrame("GAME_STATUSBAR_TABZ_STATZTAB_SMALLICONZ", iconIndex);
    m_iconIndex = iconIndex;
    return true;
}

RVA(0x000e99c0, 0x4c)
b32 CSBI_SideTab::Render() {
    if (m_hasSample) {
        CRenderBuffer* target = g_gameReg->World()->GetDisplayBuffers()->GetBackBuffer();
        m_backgroundImage->RenderFrame(target, m_drawPosition.m_x, m_drawPosition.m_y, 0);
        m_iconImage->RenderFrame(target, m_drawPosition.m_x + m_iconOffsetX, m_drawPosition.m_y, 0);
    }
    return true;
}

RVA(0x000e9a30, 0x31e)
b32 CSBI_SideTab::SerializeFields(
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
            SERIAL_WRITE_FRAME_REF(ar, world, m_backgroundImage);
            SERIAL_WRITE_FRAME_REF(ar, world, m_iconImage);
            ar->Write(&m_iconIndex, sizeof(m_iconIndex));
            ar->Write(&m_playerIndex, sizeof(m_playerIndex));
            ar->Write(&m_unitIndex, sizeof(m_unitIndex));
            ar->Write(&m_sampleMode, sizeof(m_sampleMode));
            ar->Write(&m_drawPosition, sizeof(m_drawPosition));
            ar->Write(&m_iconOffsetX, sizeof(m_iconOffsetX));
            ar->Write(&m_onLeft, sizeof(m_onLeft));
            ar->Write(&m_hasSample, sizeof(m_hasSample));
            break;
        case SERIAL_LOAD:
            SERIAL_READ_FRAME_REF(ar, world, m_backgroundImage);
            SERIAL_READ_FRAME_REF(ar, world, m_iconImage);
            ar->Read(&m_iconIndex, sizeof(m_iconIndex));
            ar->Read(&m_playerIndex, sizeof(m_playerIndex));
            ar->Read(&m_unitIndex, sizeof(m_unitIndex));
            ar->Read(&m_sampleMode, sizeof(m_sampleMode));
            ar->Read(&m_drawPosition, sizeof(m_drawPosition));
            ar->Read(&m_iconOffsetX, sizeof(m_iconOffsetX));
            ar->Read(&m_onLeft, sizeof(m_onLeft));
            ar->Read(&m_hasSample, sizeof(m_hasSample));
            break;
    }

    if (!CStatusBarItem::SerializeFields(ar, mode, typeId, payload)) {
        return false;
    }
    return true;
}
