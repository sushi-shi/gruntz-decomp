#include <Menu/StdAfx.h>

#include <rva.h>

#include <Menu/MenuItem.h>

#include <Enums.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Menu/MenuItemState.h>
#include <Menu/MenuPage.h>
#include <Menu/MenuTree.h>
#include <Wap/CImage.h>
#include <Wap/ImageSet.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Wap.h>
#include <Wap/WapFindInline.h>
#include <Wap32/CoordUnset.h>

RVA(0x00185460, 0xa9)
b32 CMenuItem::Init(
    CMenuPage* page,
    const char* name,
    const char* imageSetKey,
    i32 commandId,
    const char* targetPageKey,
    GZ_ENUM_PARAM(MenuItemFlags, i32) flags
) {
    if (!page) {
        return false;
    }
    m_flags = flags;
    m_world = page->m_world;
    m_menuTree = page->m_menuTree;
    m_page = page;
    m_itemName = name;
    m_targetPageKey = targetPageKey;
    m_commandId = commandId;
    m_secondaryCommandId = 0;
    m_commandParam = 0;
    if (HAS(m_flags, MENU_ITEM_INITIAL_DISABLED)) {
        m_state = MENU_ITEM_DISABLED;
    } else {
        m_state = MENU_ITEM_NORMAL;
    }
    if (!UsesStateAnimations()) {
        m_stateFrames = m_world->FindImageSet(imageSetKey);
        if (!m_stateFrames) {
            return false;
        }
    }
    return true;
}

RVA(0x00185510, 0x5)
void CMenuItem::Cleanup() {
    Reset();
}

RVA(0x00185520, 0x2c)
i32 CMenuItem::GetFrameWidth() {
    if (!m_stateFrames) {
        return 0;
    }
    CImage* frame = m_stateFrames->GetAt(IDX(MENU_ITEM_SELECTED));
    if (!frame) {
        return 0;
    }
    return frame->GetWidth();
}

RVA(0x00185550, 0x2c)
i32 CMenuItem::GetFrameHeight() {
    if (!m_stateFrames) {
        return 0;
    }
    CImage* frame = m_stateFrames->GetAt(IDX(MENU_ITEM_SELECTED));
    if (!frame) {
        return 0;
    }
    return frame->GetHeight();
}

RVA(0x00185580, 0x4a)
b32 CMenuItem::PostCommands() {
    if (!m_commandId) {
        return false;
    }
    HWND windowHandle = m_menuTree->m_windowHandle;
    if (windowHandle) {
        PostMessageA(windowHandle, WM_COMMAND, m_commandId, m_commandParam);
    }
    if (m_secondaryCommandId && windowHandle) {
        PostMessageA(windowHandle, WM_COMMAND, m_secondaryCommandId, 0);
    }
    return true;
}

RVA(0x001855d0, 0x6)
b32 CMenuItem::OnPageActivated() {
    return true;
}

RVA(0x001855e0, 0x8)
b32 CMenuItem::Update(u32) {
    return true;
}

RVA(0x001855f0, 0x94)
b32 CMenuItem::DrawAt(CVirtPage* target, i32 centerX, i32 centerY) {
    if (!m_stateFrames) {
        return false;
    }

    if (HasFixedCenter()) {
        centerX = m_fixedCenter.x;
        centerY = m_fixedCenter.y;
    }
    CImage* frame = m_stateFrames->GetAt(IDX(m_state));
    if (!frame) {
        return false;
    }
    frame->RenderFrame(target, centerX, centerY, IDX(SPRITE_STATE_NONE));
    m_hitRect.left = centerX - frame->GetAnchorX();
    m_hitRect.right = centerX + frame->GetAnchorX();
    m_hitRect.top = centerY - frame->GetAnchorY();
    m_hitRect.bottom = centerY + frame->GetAnchorY();
    return true;
}

RVA(0x00185690, 0x25)
b32 CMenuItem::Select(b32 playFocusSound) {
    if (playFocusSound) {
        m_menuTree->PlayFocusSound();
    }
    SetState(MENU_ITEM_SELECTED);
    return true;
}

RVA(0x001856c0, 0xd)
b32 CMenuItem::Deselect() {
    SetState(MENU_ITEM_NORMAL);
    return true;
}

RVA(0x001856d0, 0x25)
b32 CMenuItem::Activate() {
    m_menuTree->PlayActivationSound();
    PostCommands();
    m_menuTree->SetActivePageByKey(m_targetPageKey);
    return true;
}

RVA(0x00185700, 0x4b)
b32 CMenuItem::HitTest(i32 screenX, i32 screenY) {
    if (m_hitRect.left == MENU_COORD_UNSET) {
        return false;
    }
    if (screenX < m_hitRect.left) {
        return false;
    }
    if (screenX > m_hitRect.right) {
        return false;
    }
    if (screenY < m_hitRect.top) {
        return false;
    }
    if (screenY > m_hitRect.bottom) {
        return false;
    }
    return true;
}
