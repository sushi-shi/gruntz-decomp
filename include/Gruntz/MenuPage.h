#ifndef GRUNTZ_MENUPAGE_H
#define GRUNTZ_MENUPAGE_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/AnimatedMenuItem.h>
#include <Gruntz/MenuItem.h>
#include <Gruntz/MenuItemState.h>
#include <Ints.h>

class CGameWorld;
class CImageSet;
class CMenuTree;
class CRenderBuffer;

GZ_ENUM_FLAGS_BEGIN(MenuPageFlags, i32)
    MENU_PAGE_FLAGS_NONE = 0,
    MENU_PAGE_FORCE_WRAP = 0x1,
    MENU_PAGE_DISABLE_WRAP = 0x2,
    MENU_PAGE_MULTI_COLUMN = 0x4,
    MENU_PAGE_HIDE_FOCUS_CURSORS = 0x8
GZ_ENUM_FLAGS_END(MenuPageFlags, i32)
GZ_ENUM_FLAGS_OPS(MenuPageFlags)

class CMenuPage {
public:
    CMenuPage() {
        InitializeMembers();
    }
    RVA(0x00183250, 0x71)
    ~CMenuPage() {
        Reset();
    }

    void InitializeMembers() {
        m_world = NULL;
        m_menuTree = NULL;
        m_headerFrames = NULL;
        m_focusedItem = NULL;
        m_flags = MENU_PAGE_FLAGS_NONE;
    }
    CString GetPageKey();

    b32 Configure(
        CMenuTree* menuTree,
        const char* pageKey,
        const char* headerImageSetKey,
        const char* parentPageKey,
        GZ_ENUM_PARAM(MenuPageFlags, i32) flags
    );
    void Reset();
    void ClearItems();
    b32 ResolveHeaderFrames(const char* imageSetKey);
    b32 AppendItem(CMenuItem* item);

    CMenuItem* AddItem(
        const char* name,
        const char* imageSetKey,
        i32 commandId,
        const char* targetPageKey,
        GZ_ENUM_PARAM(MenuItemFlags, i32) flags
    );

    CMenuItem* AddItem(
        const char* name,
        const char* imageSetKey,
        i32 commandId,
        i32 commandParam,
        i32 secondaryCommandId,
        const char* targetPageKey,
        GZ_ENUM_PARAM(MenuItemFlags, i32) flags
    );
    b32 PrepareForActivation();
    b32 FocusInitialItem();
    b32 SetFocusedItem(CMenuItem* item, b32 playFocusSound);
    b32 UpdateItems(u32 deltaMs);
    b32 Draw(CRenderBuffer* target);
    b32 MoveFocusUp();
    b32 MoveFocusDown();
    b32 ActivateFocusedItem();
    b32 FocusItemAt(i32 screenX, i32 screenY);
    b32 ClickAt(i32 screenX, i32 screenY);
    CMenuItem* HitTest(i32 screenX, i32 screenY);
    CMenuItem* FindItemByName(const char* name);
    b32 MoveFocusUpFollowingLinks();
    b32 MoveFocusDownFollowingLinks();
    b32 DrawMultiColumn(CRenderBuffer* target);

    CAnimatedMenuItem* AddAnimatedItem(
        const char* name,
        const char* imageSetKey,
        i32 commandId,
        const char* targetPageKey,
        GZ_ENUM_PARAM(MenuItemFlags, i32) flags,
        u32 framePeriodMs
    );

    CAnimatedMenuItem* AddAnimatedItem(
        const char* name,
        const char* imageSetKey,
        i32 commandId,
        i32 commandParam,
        i32 secondaryCommandId,
        const char* targetPageKey,
        GZ_ENUM_PARAM(MenuItemFlags, i32) flags,
        u32 framePeriodMs
    );
    b32 ReturnToParentPage(b32 playActivationSound);
    b32 CanWrap();
    b32 MoveFocusRight();
    b32 MoveFocusLeft();
    b32 MoveFocusLeftFollowingLinks();
    b32 MoveFocusRightFollowingLinks();

    CMenuItem* NextItem(POSITION& position) {
        return static_cast<CMenuItem*>(m_items.GetNext(position));
    }
    CMenuItem* PrevItem(POSITION& position) {
        return static_cast<CMenuItem*>(m_items.GetPrev(position));
    }

    CGameWorld* m_world;
    CMenuTree* m_menuTree;
    CString m_parentPageKey;
    CString m_pageKey;
    CString m_initialFocusItemName;
    CPtrList m_items;

    MenuPageFlags m_flags;
    RECT m_bounds;
    i32 m_headerGap;
    i32 m_rowSpacing;
    i32 m_columnWidth;
    i32 m_rowsPerColumn;
    i32 m_columnOffsetX;
    i32 m_contentOffsetX;
    i32 m_contentOffsetY;
    CImageSet* m_headerFrames;
    CMenuItem* m_focusedItem;
};

#endif // GRUNTZ_MENUPAGE_H
