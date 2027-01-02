#include <Menu/StdAfx.h>

#include <rva.h>

#include <Menu/AnimatedMenuItem.h>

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

#include <stdio.h>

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
b32 CAnimatedMenuItem::DrawAt(CVirtPage* target, i32 centerX, i32 centerY) {
    if (HasFixedCenter()) {
        centerX = m_fixedCenter.x;
        centerY = m_fixedCenter.y;
    }
    CImage* frame = GetCurrentFrame();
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

RVA(0x00185950, 0x1b)
CImageSet* CAnimatedMenuItem::GetStateFrames() {
    switch (m_state) {
        case MENU_ITEM_NORMAL:
            return m_normalFrames;
        case MENU_ITEM_SELECTED:
            return m_selectedFrames;
        case MENU_ITEM_DISABLED:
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
