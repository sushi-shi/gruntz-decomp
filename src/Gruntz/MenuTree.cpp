#include <StdAfx.h>

#include <rva.h>

#include <Gruntz/MenuTree.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSubMgrPagesInline.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDrawWorker.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/DirectDrawMgr.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Dsndmgr/SoundBuffer.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/MenuPage.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundCueRegistryInline.h>
#include <Gruntz/SoundState.h>
#include <Image/CImage.h>
#include <Image/ImageSet.h>
#include <RectMacros.h>
#include <Utils/MapTyped.h>

#include <stddef.h>

RVA(0x00182ab0, 0x7b)
b32 CMenuTree::Configure(
    CGameWorld* world,
    HWND windowHandle,
    RECT* bounds,
    i32 headerGap,
    i32 rowSpacing,
    GZ_ENUM_PARAM(MenuTreeFlags, i32) flags
) {
    if (!world) {
        return false;
    }
    m_world = world;
    m_windowHandle = windowHandle;
    m_flags = flags;
    m_headerGap = headerGap;
    m_rowSpacing = rowSpacing;
    m_activePage = NULL;
    if (bounds) {
        CopyRect(&m_bounds, bounds);
        return true;
    }
    SET_RECT_COMPONENTS(
        m_bounds,
        0,
        0,
        world->GetDisplayBuffers()->GetFrontSurface()->GetWidth() - 1,
        world->GetDisplayBuffers()->GetFrontSurface()->GetHeight() - 1
    );
    return true;
}

RVA(0x00182b30, 0x30)
void CMenuTree::Reset() {
    ClearPages();
    InitializeMembers();
}

RVA(0x00182b60, 0x3e)
void CMenuTree::ClearPages() {
    POSITION position = m_pages.GetHeadPosition();
    while (position) {
        CMenuPage* page = static_cast<CMenuPage*>(m_pages.GetNext(position));
        delete page;
    }
    m_pages.RemoveAll();
    m_activePage = NULL;
}

RVA(0x00182ba0, 0x35)
b32 CMenuTree::AddPage(CMenuPage* page) {
    if (!page) {
        return false;
    }
    m_pages.AddTail(page);
    if (!m_activePage) {
        SetActivePage(page);
    }
    return true;
}

RVA(0x00182be0, 0x8d)
CMenuPage* CMenuTree::FindPage(const char* pageKey) {
    POSITION position = m_pages.GetHeadPosition();
    while (position) {
        CMenuPage* page = static_cast<CMenuPage*>(m_pages.GetNext(position));
        if (page) {
            if (page->GetPageKey() == pageKey) {
                return page;
            }
        }
    }
    return NULL;
}

RVA(0x00182c70, 0x38)
b32 CMenuTree::Update(u32 deltaMs) {
    if (!m_activePage) {
        return false;
    }
    if (!m_activePage->UpdateItems(deltaMs)) {
        return false;
    }
    if (!UpdateCursorAnimations(deltaMs)) {
        return false;
    }
    return true;
}

RVA(0x00182cb0, 0x26)
b32 CMenuTree::DrawActivePage() {
    if (!m_activePage) {
        return false;
    }
    CRenderBuffer* backBuffer = m_world->GetDisplayBuffers()->GetBackBuffer();
    if (!backBuffer) {
        return false;
    }
    if (!m_activePage->Draw(backBuffer)) {
        return false;
    }
    return true;
}

RVA(0x00182ce0, 0x36)
b32 CMenuTree::PresentFrame() {
    FlipFrontAndRestoreOverlay(m_world->GetDisplayBuffers());
    return true;
}

RVA(0x00182d20, 0x16)
b32 CMenuTree::MoveFocusUp() {
    if (!m_activePage) {
        return false;
    }
    if (!m_activePage->MoveFocusUp()) {
        return false;
    }
    return true;
}

RVA(0x00182d40, 0x16)
b32 CMenuTree::MoveFocusDown() {
    if (!m_activePage) {
        return false;
    }
    if (!m_activePage->MoveFocusDown()) {
        return false;
    }
    return true;
}

RVA(0x00182d60, 0x16)
b32 CMenuTree::ActivateFocusedItem() {
    if (!m_activePage) {
        return false;
    }
    if (!m_activePage->ActivateFocusedItem()) {
        return false;
    }
    return true;
}

RVA(0x00182d80, 0x18)
b32 CMenuTree::ReturnToParentPage() {
    if (!m_activePage) {
        return false;
    }
    if (!m_activePage->ReturnToParentPage(true)) {
        return false;
    }
    return true;
}

RVA(0x00182da0, 0x2a)
b32 CMenuTree::SetActivePage(CMenuPage* page) {
    if (!page) {
        return false;
    }
    m_activePage = page;
    page->PrepareForActivation();
    m_activePage->FocusInitialItem();
    return true;
}

RVA(0x00182dd0, 0x19)
b32 CMenuTree::SetActivePageByKey(const char* pageKey) {
    return SetActivePage(FindPage(pageKey));
}

RVA(0x00182df0, 0x69)
b32 CMenuTree::ConfigureLeftCursorAnimation(
    const char* imageSetKey,
    u32 framePeriodMs,
    i32 offsetX
) {
    if (!m_world) {
        return false;
    }
    m_leftCursorFrames = m_world->FindImageSet(imageSetKey);
    if (!m_leftCursorFrames) {
        return false;
    }
    m_leftCursorFrame =
        IMAGE_SET_FRAME_AT_UNCHECKED(m_leftCursorFrames, m_leftCursorFrames->GetMinIndex());
    m_leftCursorFrameIndex = m_leftCursorFrames->GetMinIndex();
    m_leftCursorFramePeriodMs = framePeriodMs;
    m_leftCursorFrameTimerMs = framePeriodMs;
    m_leftCursorOffsetX = offsetX;
    return true;
}

RVA(0x00182e60, 0x69)
b32 CMenuTree::ConfigureRightCursorAnimation(
    const char* imageSetKey,
    u32 framePeriodMs,
    i32 offsetX
) {
    if (!m_world) {
        return false;
    }
    m_rightCursorFrames = m_world->FindImageSet(imageSetKey);
    if (!m_rightCursorFrames) {
        return false;
    }
    m_rightCursorFrame =
        IMAGE_SET_FRAME_AT_UNCHECKED(m_rightCursorFrames, m_rightCursorFrames->GetMinIndex());
    m_rightCursorFrameIndex = m_rightCursorFrames->GetMinIndex();
    m_rightCursorFramePeriodMs = framePeriodMs;
    m_rightCursorFrameTimerMs = framePeriodMs;
    m_rightCursorOffsetX = offsetX;
    return true;
}

RVA(0x00182ed0, 0xbc)
b32 CMenuTree::UpdateCursorAnimations(u32 deltaMs) {
    if (m_leftCursorFrames) {
        if (m_leftCursorFrameTimerMs > deltaMs) {
            m_leftCursorFrameTimerMs -= deltaMs;
        } else {
            m_leftCursorFrameTimerMs = m_leftCursorFramePeriodMs;
            m_leftCursorFrameIndex++;
            m_leftCursorFrame = m_leftCursorFrames->GetAt(m_leftCursorFrameIndex);
            if (!m_leftCursorFrame) {
                m_leftCursorFrame = IMAGE_SET_FRAME_AT_UNCHECKED(
                    m_leftCursorFrames,
                    m_leftCursorFrames->GetMinIndex()
                );
                m_leftCursorFrameIndex = m_leftCursorFrames->GetMinIndex();
            }
        }
    }
    if (m_rightCursorFrames) {
        if (m_rightCursorFrameTimerMs > deltaMs) {
            m_rightCursorFrameTimerMs -= deltaMs;
        } else {
            m_rightCursorFrameTimerMs = m_rightCursorFramePeriodMs;
            m_rightCursorFrameIndex++;
            m_rightCursorFrame = m_rightCursorFrames->GetAt(m_rightCursorFrameIndex);
            if (!m_rightCursorFrame) {
                m_rightCursorFrame = IMAGE_SET_FRAME_AT_UNCHECKED(
                    m_rightCursorFrames,
                    m_rightCursorFrames->GetMinIndex()
                );
                m_rightCursorFrameIndex = m_rightCursorFrames->GetMinIndex();
            }
        }
    }
    return true;
}

RVA(0x00182f90, 0x92)
b32 CMenuTree::DrawFocusCursors(CRenderBuffer* target, CMenuItem* item, i32 centerX, i32 centerY) {
    if (!item) {
        return false;
    }
    if (item->HasFixedCenter()) {
        Coord fixedCenter = item->GetFixedCenter();
        centerX = fixedCenter.m_x;
        centerY = fixedCenter.m_y;
    }
    if (m_leftCursorFrame) {
        i32 cursorX = -(item->GetFrameWidth() / 2) - m_leftCursorOffsetX + centerX;
        m_leftCursorFrame->RenderFrame(target, cursorX, centerY, 0);
    }
    if (m_rightCursorFrame) {
        i32 cursorX = centerX + item->GetFrameWidth() / 2 + m_rightCursorOffsetX;
        m_rightCursorFrame->RenderFrame(target, cursorX, centerY, 0);
    }
    return true;
}

RVA(0x00183030, 0x7b)
b32 CMenuTree::PlayFocusSound() {
    if (m_focusSoundKey.IsEmpty()) {
        return false;
    }
    return PlayRegistryCueIfElapsed(m_world->SoundRegistry(), m_focusSoundKey);
}

RVA(0x001830b0, 0x7b)
b32 CMenuTree::PlayActivationSound() {
    if (m_activationSoundKey.IsEmpty()) {
        return false;
    }
    return PlayRegistryCueIfElapsed(m_world->SoundRegistry(), m_activationSoundKey);
}

RVA(0x00183130, 0x16)
b32 CMenuTree::MoveFocusLeft() {
    if (!m_activePage) {
        return false;
    }
    if (!m_activePage->MoveFocusLeft()) {
        return false;
    }
    return true;
}

RVA(0x00183150, 0x16)
b32 CMenuTree::MoveFocusRight() {
    if (!m_activePage) {
        return false;
    }
    if (!m_activePage->MoveFocusRight()) {
        return false;
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00183170, 0x24)
b32 CMenuTree::FocusItemAt(i32 screenX, i32 screenY) {
    if (!m_activePage) {
        return false;
    }
    if (!m_activePage->FocusItemAt(screenX, screenY)) {
        return false;
    }
    return true;
}

RVA(0x001831a0, 0x24)
b32 CMenuTree::ClickAt(i32 screenX, i32 screenY) {
    if (!m_activePage) {
        return false;
    }
    if (!m_activePage->ClickAt(screenX, screenY)) {
        return false;
    }
    return true;
}

RVA(0x001831d0, 0x16)
b32 CMenuTree::MoveFocusLeftFollowingLinks() {
    if (!m_activePage) {
        return false;
    }
    if (!m_activePage->MoveFocusLeftFollowingLinks()) {
        return false;
    }
    return true;
}

RVA(0x001831f0, 0x16)
b32 CMenuTree::MoveFocusRightFollowingLinks() {
    if (!m_activePage) {
        return false;
    }
    if (!m_activePage->MoveFocusRightFollowingLinks()) {
        return false;
    }
    return true;
}

RVA(0x00183210, 0x16)
b32 CMenuTree::MoveFocusUpFollowingLinks() {
    if (!m_activePage) {
        return false;
    }
    if (!m_activePage->MoveFocusUpFollowingLinks()) {
        return false;
    }
    return true;
}

RVA(0x00183230, 0x16)
b32 CMenuTree::MoveFocusDownFollowingLinks() {
    if (!m_activePage) {
        return false;
    }
    if (!m_activePage->MoveFocusDownFollowingLinks()) {
        return false;
    }
    return true;
}
