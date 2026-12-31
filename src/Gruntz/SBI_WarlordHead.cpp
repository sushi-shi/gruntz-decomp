#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/StatusBarTabWidgets.h>
#include <Gruntz/WarlordHeadState.h>
#include <Image/CImageShade.h>
#include <Image/ImageSet.h>
#include <Ints.h>
#include <Io/FileMem.h>

GZ_ENUM_CONST_BEGIN(WarlordHeadFrame)
    WARLORD_HEAD_FRAME_NORMAL = 1,
    WARLORD_HEAD_FRAME_OUT = 2,
    WARLORD_HEAD_FRAME_VIEWED_BACKGROUND = 3,
    WARLORD_HEAD_FRAME_BACKGROUND = 4
GZ_ENUM_CONST_END(WarlordHeadFrame)

RVA(0x000eb6b0, 0x67)
b32 CSBI_WarlordHead::SetupImage(
    CStatusBarMgr* owner,
    CGameWorld* world,
    SbiCommandId cmd,
    StatusBarTab tab,
    RECT rc,
    const char* key,
    i32 frameIndex,
    i32 unused
) {
    if (!CSBI_ImageSet::SetupImage(owner, world, cmd, tab, rc, key, frameIndex, unused)) {
        return false;
    }
    SetDisplayState(IDX(WARLORD_HEAD_NORMAL));
    return true;
}

RVA(0x000eb740, 0xb3)
b32 CSBI_WarlordHead::SetHeadShading(ShadeMode shadeMode, CShadeTable* shadeTable) {
    if (m_frameSet == NULL) {
        return false;
    }

    CImage* head = m_frameSet->GetAt(WARLORD_HEAD_FRAME_NORMAL);
    if (head == NULL) {
        return false;
    }
    SetImageShadeMode(head, shadeMode);
    SetImageShadeTable(head, shadeTable);

    head = m_frameSet->GetAt(WARLORD_HEAD_FRAME_OUT);
    if (head == NULL) {
        return false;
    }
    SetImageShadeMode(head, shadeMode);
    SetImageShadeTable(head, shadeTable);
    return true;
}

RVA(0x000eb830, 0x31)
b32 CSBI_WarlordHead::SetDisplayState(i32 state) {
    if (state == IDX(WARLORD_HEAD_NORMAL) || state == IDX(WARLORD_HEAD_VIEWED)) {
        m_displayState = state;
        m_frameIndex = WARLORD_HEAD_FRAME_NORMAL;
        return true;
    }
    m_displayState = state;
    m_frameIndex = WARLORD_HEAD_FRAME_OUT;
    return true;
}

RVA(0x000eb880, 0xbd)
b32 CSBI_WarlordHead::Render() {
    if (m_redrawFrames > 0) {
        m_redrawFrames--;
        CRenderBuffer* target = g_gameReg->World()->GetDisplayBuffers()->GetBackBuffer();

        CImage* background;
        if (m_displayState == IDX(WARLORD_HEAD_VIEWED)) {
            background = m_frameSet->GetAt(WARLORD_HEAD_FRAME_VIEWED_BACKGROUND);
        } else {
            background = m_frameSet->GetAt(WARLORD_HEAD_FRAME_BACKGROUND);
        }
        if (background != NULL) {
            background->RenderFrame(
                target,
                m_rect.left + background->GetAnchorX(),
                m_rect.top + background->GetAnchorY(),
                0
            );
        }

        CImage* head = m_frameSet->GetAt(m_frameIndex);
        SetFrame(head);
        if (head != NULL) {
            head->RenderFrame(
                target,
                m_rect.left + head->GetAnchorX(),
                m_rect.top + head->GetAnchorY(),
                0
            );
        }
    }
    return true;
}

RVA(0x000eb970, 0x72)
b32 CSBI_WarlordHead::SerializeFields(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload
) {
    if (ar == NULL) {
        return false;
    }
    if (g_gameReg->World() == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_LOAD:
            ar->Read(&m_displayState, sizeof(m_displayState));
            break;
        case SERIAL_SAVE:
            ar->Write(&m_displayState, sizeof(m_displayState));
            break;
    }
    if (!CSBI_ImageSet::SerializeFields(ar, mode, typeId, payload)) {
        return false;
    }
    return true;
}
