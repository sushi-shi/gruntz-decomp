#include <StdAfx.h>

#include <rva.h>

#include <Gruntz/MenuPage.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawWorker.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Enums.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/MenuItemState.h>
#include <Gruntz/MenuTree.h>
#include <Gruntz/Sprite.h>
#include <Image/CImage.h>

#include <new>
#include <stddef.h>

RVA(0x001832d0, 0x20)
CString CMenuPage::GetPageKey() {
    return m_pageKey;
}

RVA(0x001832f0, 0xa5)
b32 CMenuPage::Configure(
    CMenuTree* menuTree,
    const char* pageKey,
    const char* headerImageSetKey,
    const char* parentPageKey,
    GZ_ENUM_PARAM(MenuPageFlags, i32) flags
) {
    if (!menuTree) {
        return false;
    }
    m_world = menuTree->m_world;
    m_menuTree = menuTree;
    m_pageKey = pageKey;
    m_parentPageKey = parentPageKey;
    m_rowSpacing = menuTree->m_rowSpacing;
    m_headerGap = menuTree->m_headerGap;
    m_flags = flags;
    m_bounds = menuTree->m_bounds;
    m_contentOffsetX = 0;
    m_contentOffsetY = 0;
    m_headerFrames = m_world->FindImageSet(headerImageSetKey);
    if (!m_headerFrames) {
        return false;
    }
    return true;
}

RVA(0x001833a0, 0x1a)
void CMenuPage::Reset() {
    ClearItems();
    InitializeMembers();
}

RVA(0x001833c0, 0x2b)
void CMenuPage::ClearItems() {
    POSITION position = m_items.GetHeadPosition();
    while (position) {
        CMenuItem* item = NextItem(position);
        delete item;
    }
    m_items.RemoveAll();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001833f0, 0x38)
b32 CMenuPage::ResolveHeaderFrames(const char* imageSetKey) {
    m_headerFrames = m_world->FindImageSet(imageSetKey);
    if (!m_headerFrames) {
        return false;
    }
    return true;
}

RVA(0x00183430, 0x24)
b32 CMenuPage::AppendItem(CMenuItem* item) {
    if (!item) {
        return false;
    }
    item->m_listPosition = m_items.AddTail(item);
    return true;
}

RVA(0x00183460, 0x13d)
CMenuItem* CMenuPage::AddItem(
    const char* name,
    const char* imageSetKey,
    i32 commandId,
    const char* targetPageKey,
    GZ_ENUM_PARAM(MenuItemFlags, i32) flags
) {
    CMenuItem* item = new CMenuItem();

    if (!item->Init(this, name, imageSetKey, commandId, targetPageKey, flags)) {
        delete item;
        return NULL;
    }
    if (!AppendItem(item)) {
        return NULL;
    }
    return item;
}

RVA(0x001835a0, 0x14b)
CMenuItem* CMenuPage::AddItem(
    const char* name,
    const char* imageSetKey,
    i32 commandId,
    i32 commandParam,
    i32 secondaryCommandId,
    const char* targetPageKey,
    GZ_ENUM_PARAM(MenuItemFlags, i32) flags
) {
    CMenuItem* item = new CMenuItem();
    if (!item->Init(this, name, imageSetKey, commandId, targetPageKey, flags)) {
        delete item;
        return NULL;
    }
    item->SetCommandParam(commandParam);
    item->SetSecondaryCommandId(secondaryCommandId);
    if (!AppendItem(item)) {
        return NULL;
    }
    return item;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001836f0, 0x160)
CAnimatedMenuItem* CMenuPage::AddAnimatedItem(
    const char* name,
    const char* imageSetKey,
    i32 commandId,
    const char* targetPageKey,
    GZ_ENUM_PARAM(MenuItemFlags, i32) flags,
    u32 framePeriodMs
) {
    CAnimatedMenuItem* item = new CAnimatedMenuItem();
    if (!item->Init(this, name, imageSetKey, commandId, targetPageKey, flags)) {
        delete item;
        return NULL;
    }
    item->SetFramePeriod(framePeriodMs);
    if (!AppendItem(item)) {
        return NULL;
    }
    return item;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00183850, 0x13b)
CAnimatedMenuItem* CMenuPage::AddAnimatedItem(
    const char* name,
    const char* imageSetKey,
    i32 commandId,
    i32 commandParam,
    i32 secondaryCommandId,
    const char* targetPageKey,
    GZ_ENUM_PARAM(MenuItemFlags, i32) flags,
    u32 framePeriodMs
) {
    CAnimatedMenuItem* item = new CAnimatedMenuItem();
    if (!item->Init(this, name, imageSetKey, commandId, targetPageKey, flags)) {
        delete item;
        return NULL;
    }
    item->SetFramePeriod(framePeriodMs);
    item->SetCommandParam(commandParam);
    item->SetSecondaryCommandId(secondaryCommandId);
    if (!AppendItem(item)) {
        return NULL;
    }
    return item;
}
RVA(0x00183990, 0x38)
b32 CMenuPage::PrepareForActivation() {
    if (m_focusedItem) {
        m_focusedItem->Deselect();
        m_focusedItem = NULL;
    }
    POSITION position = m_items.GetHeadPosition();
    while (position) {
        CMenuItem* item = NextItem(position);
        if (item) {
            item->OnPageActivated();
        }
    }
    return true;
}

RVA(0x001839d0, 0xff)
b32 CMenuPage::FocusInitialItem() {
    if (!m_initialFocusItemName.IsEmpty()) {
        POSITION position = m_items.GetHeadPosition();
        while (position) {
            CMenuItem* item = NextItem(position);
            if (item && item->GetItemName() == m_initialFocusItemName) {
                if (item->IsSelectable() && SetFocusedItem(item, false)) {
                    return true;
                }
            }
        }
    }
    POSITION position = m_items.GetHeadPosition();
    while (position) {
        CMenuItem* item = NextItem(position);
        if (item && item->IsSelectable() && SetFocusedItem(item, false)) {
            return true;
        }
    }
    return false;
}

RVA(0x00183ad0, 0x57)
b32 CMenuPage::SetFocusedItem(CMenuItem* item, b32 playFocusSound) {
    if (!item) {
        return false;
    }
    if (item->m_state == MENUSTATE_SELECTED) {
        return true;
    }
    if (item->m_state != MENUSTATE_NORMAL) {
        return false;
    }
    if (m_focusedItem) {
        m_focusedItem->Deselect();
    }
    m_focusedItem = item;
    if (!item->Select(playFocusSound)) {
        return false;
    }
    return true;
}

RVA(0x00183b30, 0x2c)
b32 CMenuPage::UpdateItems(u32 deltaMs) {
    POSITION position = m_items.GetHeadPosition();
    while (position) {
        CMenuItem* item = NextItem(position);
        if (item) {
            item->Update(deltaMs);
        }
    }
    return true;
}

RVA(0x00183b60, 0xe8)
b32 CMenuPage::Draw(CRenderBuffer* target) {
    if (HAS(m_flags, MENU_PAGE_MULTI_COLUMN)) {
        return DrawMultiColumn(target);
    }
    i32 centerX = m_bounds.left + (m_bounds.right - m_bounds.left + 1) / 2 + m_contentOffsetX;
    i32 drawY = m_bounds.top + m_contentOffsetY;
    if (m_headerFrames) {
        CImage* headerFrame =
            IMAGE_SET_FRAME_AT_UNCHECKED(m_headerFrames, m_headerFrames->GetMinIndex());
        if (headerFrame) {
            drawY += headerFrame->GetAnchorY();
            headerFrame->RenderFrame(target, centerX, drawY, 0);
            drawY += headerFrame->GetAnchorY() + m_headerGap;
        }
    }
    POSITION position = m_items.GetHeadPosition();
    while (position) {
        CMenuItem* item = NextItem(position);
        if (item) {
            drawY += item->GetFrameHeight() / 2;
            item->DrawAt(target, centerX, drawY);
            if (item->m_state == MENUSTATE_SELECTED
                && !HAS(m_flags, MENU_PAGE_HIDE_FOCUS_CURSORS)) {
                m_menuTree->DrawFocusCursors(target, item, centerX, drawY);
            }
            drawY += item->GetFrameHeight() / 2;
            drawY += m_rowSpacing;
        }
    }
    return true;
}

RVA(0x00183c50, 0xbc)
b32 CMenuPage::MoveFocusUp() {
    if (!m_focusedItem) {
        return false;
    }
    POSITION position = m_focusedItem->m_listPosition;
    if (!position) {
        return false;
    }
    CMenuItem* candidate = NULL;
    PrevItem(position);
    while (position) {
        candidate = PrevItem(position);
        if (candidate && candidate->IsSelectable()) {
            position = NULL;
        } else {
            candidate = NULL;
        }
    }
    if (!candidate) {
        if (CanWrap()) {
            position = m_focusedItem->m_listPosition;
            if (!position) {
                return false;
            }
            NextItem(position);
            while (position) {
                CMenuItem* item = NextItem(position);
                if (item && item->IsSelectable()) {
                    candidate = item;
                }
            }
        }
        if (!candidate) {
            return false;
        }
    }
    if (!candidate->IsSelectable()) {
        return false;
    }
    if (candidate == m_focusedItem) {
        return false;
    }
    if (!SetFocusedItem(candidate, true)) {
        return false;
    }
    return true;
}

RVA(0x00183d10, 0xbc)
b32 CMenuPage::MoveFocusDown() {
    if (!m_focusedItem) {
        return false;
    }
    POSITION position = m_focusedItem->m_listPosition;
    if (!position) {
        return false;
    }
    CMenuItem* candidate = NULL;
    NextItem(position);
    while (position) {
        candidate = NextItem(position);
        if (candidate && candidate->IsSelectable()) {
            position = NULL;
        } else {
            candidate = NULL;
        }
    }
    if (!candidate) {
        if (CanWrap()) {
            position = m_focusedItem->m_listPosition;
            if (!position) {
                return false;
            }
            PrevItem(position);
            while (position) {
                CMenuItem* item = PrevItem(position);
                if (item && item->IsSelectable()) {
                    candidate = item;
                }
            }
        }
        if (!candidate) {
            return false;
        }
    }
    if (!candidate->IsSelectable()) {
        return false;
    }
    if (candidate == m_focusedItem) {
        return false;
    }
    if (!SetFocusedItem(candidate, true)) {
        return false;
    }
    return true;
}

RVA(0x00183dd0, 0x16)
b32 CMenuPage::ActivateFocusedItem() {
    if (!m_focusedItem) {
        return false;
    }
    if (!m_focusedItem->Activate()) {
        return false;
    }
    return true;
}

RVA(0x00183df0, 0x3d)
b32 CMenuPage::ReturnToParentPage(b32 playActivationSound) {
    if (m_parentPageKey.IsEmpty()) {
        return false;
    }
    if (!m_menuTree->SetActivePageByKey(m_parentPageKey)) {
        return false;
    }
    if (playActivationSound) {
        m_menuTree->PlayActivationSound();
    }
    return true;
}

RVA(0x00183e30, 0x1f)
b32 CMenuPage::CanWrap() {
    if (HAS(m_flags, MENU_PAGE_DISABLE_WRAP)) {
        return false;
    }
    if (HAS(m_flags, MENU_PAGE_FORCE_WRAP)) {
        return true;
    }
    if (HAS(m_menuTree->m_flags, MENU_TREE_WRAP)) {
        return true;
    }
    return false;
}

RVA(0x00183e50, 0x11c)
b32 CMenuPage::DrawMultiColumn(CRenderBuffer* target) {
    i32 centerX = m_bounds.left + (m_bounds.right - m_bounds.left + 1) / 2 + m_contentOffsetX;
    i32 drawY = m_bounds.top + m_contentOffsetY;
    if (m_headerFrames) {
        CImage* headerFrame =
            IMAGE_SET_FRAME_AT_UNCHECKED(m_headerFrames, m_headerFrames->GetMinIndex());
        if (headerFrame) {
            drawY += headerFrame->GetAnchorY();
            headerFrame->RenderFrame(target, centerX, drawY, 0);
            drawY += headerFrame->GetAnchorY() + m_headerGap;
        }
    }
    i32 columnX = m_bounds.left + m_columnWidth / 2 + m_columnOffsetX;
    i32 firstRowY = drawY;
    i32 rowInColumn = 0;
    POSITION position = m_items.GetHeadPosition();
    while (position) {
        CMenuItem* item = NextItem(position);
        if (item) {
            drawY += item->GetFrameHeight() / 2;
            item->DrawAt(target, columnX, drawY);
            if (item->m_state == MENUSTATE_SELECTED
                && !HAS(m_flags, MENU_PAGE_HIDE_FOCUS_CURSORS)) {
                m_menuTree->DrawFocusCursors(target, item, columnX, drawY);
            }
            drawY += item->GetFrameHeight() / 2;
            drawY += m_rowSpacing;
        }
        if (++rowInColumn >= m_rowsPerColumn) {
            columnX += m_columnWidth;
            drawY = firstRowY;
            rowInColumn = 0;
        }
    }
    return true;
}

RVA(0x00183f70, 0x74)
b32 CMenuPage::MoveFocusRight() {
    if (!m_focusedItem) {
        return false;
    }
    if (!HAS(m_flags, MENU_PAGE_MULTI_COLUMN)) {
        return false;
    }
    POSITION position = m_focusedItem->m_listPosition;
    if (!position) {
        return false;
    }
    CMenuItem* candidate = NULL;
    for (i32 i = 0; i <= m_rowsPerColumn; i++) {
        if (position) {
            candidate = NextItem(position);
        } else {
            candidate = NULL;
        }
    }
    if (!candidate) {
        return false;
    }
    if (!candidate->IsSelectable()) {
        return false;
    }
    if (candidate == m_focusedItem) {
        return false;
    }
    if (!SetFocusedItem(candidate, true)) {
        return false;
    }
    return true;
}

RVA(0x00183ff0, 0x75)
b32 CMenuPage::MoveFocusLeft() {
    if (!m_focusedItem) {
        return false;
    }
    if (!HAS(m_flags, MENU_PAGE_MULTI_COLUMN)) {
        return false;
    }
    POSITION position = m_focusedItem->m_listPosition;
    if (!position) {
        return false;
    }
    CMenuItem* candidate = NULL;
    for (i32 i = 0; i <= m_rowsPerColumn; i++) {
        if (position) {
            candidate = PrevItem(position);
        } else {
            candidate = NULL;
        }
    }
    if (!candidate) {
        return false;
    }
    if (!candidate->IsSelectable()) {
        return false;
    }
    if (candidate == m_focusedItem) {
        return false;
    }
    if (!SetFocusedItem(candidate, true)) {
        return false;
    }
    return true;
}

RVA(0x00184070, 0x30)
b32 CMenuPage::FocusItemAt(i32 screenX, i32 screenY) {
    CMenuItem* hitItem = HitTest(screenX, screenY);
    if (!hitItem) {
        return false;
    }
    if (!SetFocusedItem(hitItem, true)) {
        return false;
    }
    return true;
}

RVA(0x001840a0, 0x57)
b32 CMenuPage::ClickAt(i32 screenX, i32 screenY) {
    CMenuItem* hitItem = HitTest(screenX, screenY);
    if (!hitItem) {
        return false;
    }
    if (!SetFocusedItem(hitItem, false)) {
        return false;
    }
    if (!ActivateFocusedItem()) {
        return false;
    }
    FocusItemAt(screenX, screenY);
    return true;
}

RVA(0x00184100, 0x4a)
CMenuItem* CMenuPage::HitTest(i32 screenX, i32 screenY) {
    POSITION position = m_items.GetHeadPosition();
    while (position) {
        CMenuItem* item = NextItem(position);
        if (item && item->HitTest(screenX, screenY)) {
            return item;
        }
    }
    return NULL;
}

RVA(0x00184150, 0xe0)
CMenuItem* CMenuPage::FindItemByName(const char* name) {
    if (!name) {
        return NULL;
    }
    CString requestedName(name);
    POSITION position = m_items.GetHeadPosition();
    while (position) {
        CMenuItem* item = NextItem(position);
        if (item && requestedName == item->GetItemName()) {
            return item;
        }
    }
    return NULL;
}

RVA(0x00184230, 0xd2)
b32 CMenuPage::MoveFocusLeftFollowingLinks() {
    if (!m_focusedItem) {
        return false;
    }
    CMenuItem* item = FindItemByName(m_focusedItem->GetLeftItemName());
    if (item) {
        if (!item->IsSelectable()) {
            return false;
        }
        if (item == m_focusedItem) {
            return false;
        }
        return SetFocusedItem(item, true);
    }
    return MoveFocusLeft();
}

RVA(0x00184310, 0xd2)
b32 CMenuPage::MoveFocusRightFollowingLinks() {
    if (!m_focusedItem) {
        return false;
    }
    CMenuItem* item = FindItemByName(m_focusedItem->GetRightItemName());
    if (item) {
        if (!item->IsSelectable()) {
            return false;
        }
        if (item == m_focusedItem) {
            return false;
        }
        return SetFocusedItem(item, true);
    }
    return MoveFocusRight();
}

RVA(0x001843f0, 0xd2)
b32 CMenuPage::MoveFocusUpFollowingLinks() {
    if (!m_focusedItem) {
        return false;
    }
    CMenuItem* item = FindItemByName(m_focusedItem->GetUpItemName());
    if (item) {
        if (!item->IsSelectable()) {
            return false;
        }
        if (item == m_focusedItem) {
            return false;
        }
        return SetFocusedItem(item, true);
    }
    return MoveFocusUp();
}

RVA(0x001844d0, 0xd2)
b32 CMenuPage::MoveFocusDownFollowingLinks() {
    if (!m_focusedItem) {
        return false;
    }
    CMenuItem* item = FindItemByName(m_focusedItem->GetDownItemName());
    if (item) {
        if (!item->IsSelectable()) {
            return false;
        }
        if (item == m_focusedItem) {
            return false;
        }
        return SetFocusedItem(item, true);
    }
    return MoveFocusDown();
}

RVA_COMPGEN(0x00184670, 0x1e, ??_GCMenuItem@@UAEPAXI@Z)
RVA_COMPGEN(0x00184690, 0x91, ??1CMenuItem@@UAE@XZ)
RVA_COMPGEN(0x00184730, 0x41, ?Reset@CMenuItem@@UAEXXZ)
RVA_COMPGEN(0x001847c0, 0x1e, ??_GCAnimatedMenuItem@@UAEPAXI@Z)
RVA_COMPGEN(0x001847e0, 0xa6, ??1CAnimatedMenuItem@@UAE@XZ)
