#include <StdAfx.h>

#include <rva.h>

#include <Gruntz/MenuItem.h>

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawWorker.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Enums.h>
#include <Gruntz/AnimatedMenuItem.h>
#include <Gruntz/ChatBoxOwner.h>
#include <Gruntz/MenuItemState.h>
#include <Gruntz/MenuPage.h>
#include <Gruntz/MenuTree.h>
#include <Image/CImage.h>
#include <Wap32/CoordUnset.h>

#include <stdio.h>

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
        m_state = MENUSTATE_DISABLED;
    } else {
        m_state = MENUSTATE_NORMAL;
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
    CImage* frame = m_stateFrames->GetAt(IDX(MENUSTATE_SELECTED));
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
    CImage* frame = m_stateFrames->GetAt(IDX(MENUSTATE_SELECTED));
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
b32 CMenuItem::DrawAt(CRenderBuffer* target, i32 centerX, i32 centerY) {
    if (!m_stateFrames) {
        return false;
    }

    if (HasFixedCenter()) {
        centerX = m_fixedCenter.m_x;
        centerY = m_fixedCenter.m_y;
    }
    CImage* frame = m_stateFrames->GetAt(IDX(m_state));
    if (!frame) {
        return false;
    }
    frame->RenderFrame(target, centerX, centerY, 0);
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
    SetState(MENUSTATE_SELECTED);
    return true;
}

RVA(0x001856c0, 0xd)
b32 CMenuItem::Deselect() {
    SetState(MENUSTATE_NORMAL);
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
    if (m_hitRect.left == UNINIT_FILL) {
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

RVA(0x00185750, 0x123)
b32 CAnimatedMenuItem::Init(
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
    if (!CMenuItem::Init(page, name, imageSetKey, commandId, targetPageKey, flags)) {
        return false;
    }
    m_frameIndex = 0;
    m_frameTimerMs = 0;
    m_framePeriodMs = 100;

    char imageSetName[128];

    sprintf(imageSetName, "%s_NORMAL", imageSetKey);
    m_normalFrames = m_world->FindImageSet(imageSetName);

    sprintf(imageSetName, "%s_SELECTED", imageSetKey);
    m_selectedFrames = m_world->FindImageSet(imageSetName);

    sprintf(imageSetName, "%s_DISABLED", imageSetKey);
    m_disabledFrames = m_world->FindImageSet(imageSetName);

    return true;
}

RVA(0x00185880, 0xe)
i32 CAnimatedMenuItem::GetFrameWidth() {
    CImage* frame = GetCurrentFrame();
    if (!frame) {
        return 0;
    }
    return frame->GetWidth();
}

RVA(0x00185890, 0xe)
i32 CAnimatedMenuItem::GetFrameHeight() {
    CImage* frame = GetCurrentFrame();
    if (!frame) {
        return 0;
    }
    return frame->GetHeight();
}

RVA(0x001858a0, 0x2b)
b32 CAnimatedMenuItem::Update(u32 deltaMs) {
    if (deltaMs >= m_frameTimerMs) {
        m_frameTimerMs = m_framePeriodMs;
        AdvanceFrame();
    } else {
        m_frameTimerMs -= deltaMs;
    }
    return true;
}

RVA(0x001858d0, 0x72)
b32 CAnimatedMenuItem::DrawAt(CRenderBuffer* target, i32 centerX, i32 centerY) {
    if (HasFixedCenter()) {
        centerX = m_fixedCenter.m_x;
        centerY = m_fixedCenter.m_y;
    }
    CImage* frame = GetCurrentFrame();
    if (!frame) {
        return false;
    }
    frame->RenderFrame(target, centerX, centerY, 0);
    m_hitRect.left = centerX - frame->GetAnchorX();
    m_hitRect.right = centerX + frame->GetAnchorX();
    m_hitRect.top = centerY - frame->GetAnchorY();
    m_hitRect.bottom = centerY + frame->GetAnchorY();
    return true;
}

RVA(0x00185950, 0x1b)
CImageSet* CAnimatedMenuItem::GetStateFrames() {
    switch (m_state) {
        case MENUSTATE_NORMAL:
            return m_normalFrames;
        case MENUSTATE_SELECTED:
            return m_selectedFrames;
        case MENUSTATE_DISABLED:
            return m_disabledFrames;
    }
    return NULL;
}

RVA(0x00185970, 0x4d)
CImage* CAnimatedMenuItem::GetCurrentFrame() {
    CImageSet* imageSet = GetStateFrames();
    if (!imageSet) {
        return NULL;
    }

    CImage* frame = imageSet->GetAt(m_frameIndex);
    if (!frame) {
        m_frameIndex = imageSet->GetMinIndex();
        frame = imageSet->GetAt(m_frameIndex);
    }
    return frame;
}

RVA(0x001859c0, 0x4e)
b32 CAnimatedMenuItem::AdvanceFrame() {
    if (!GetCurrentFrame()) {
        return false;
    }
    m_frameIndex++;
    if (HAS(m_flags, MENU_ITEM_HOLD_FINAL_ANIMATION_FRAME)) {
        CImageSet* imageSet = GetStateFrames();
        if (imageSet && m_frameIndex > imageSet->GetMaxIndex()) {
            m_frameIndex--;
            return true;
        }
    }
    return GetCurrentFrame() != NULL;
}
