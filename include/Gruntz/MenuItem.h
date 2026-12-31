#ifndef GRUNTZ_MENUITEM_H
#define GRUNTZ_MENUITEM_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/MenuItemState.h>
#include <Ints.h>
#include <Wap32/CoordUnset.h>

GZ_ENUM_FLAGS_BEGIN(MenuItemFlags, i32)
    MENU_ITEM_FLAGS_NONE = 0,
    MENU_ITEM_INITIAL_DISABLED = 0x1,
    MENU_ITEM_HOLD_FINAL_ANIMATION_FRAME = 0x10000
GZ_ENUM_FLAGS_END(MenuItemFlags, i32)
GZ_ENUM_FLAGS_OPS(MenuItemFlags)

class CGameWorld;
class CImageSet;
class CMenuPage;
class CMenuTree;
class CRenderBuffer;

class CMenuItem {
public:
    CMenuItem();
    virtual ~CMenuItem();

    virtual b32 Init(
        CMenuPage* page,
        const char* name,
        const char* imageSetKey,
        i32 commandId,
        const char* targetPageKey,
        GZ_ENUM_PARAM(MenuItemFlags, i32) flags
    );

    virtual void Cleanup();
    virtual void Reset();
    virtual i32 GetFrameHeight();
    virtual i32 GetFrameWidth();

    RVA(0x001845b0, 0x20)
    CString GetItemName() {
        return m_itemName;
    }
    RVA(0x001845d0, 0x20)
    CString GetLeftItemName() {
        return m_leftItemName;
    }
    RVA(0x001845f0, 0x20)
    CString GetRightItemName() {
        return m_rightItemName;
    }
    RVA(0x00184610, 0x20)
    CString GetUpItemName() {
        return m_upItemName;
    }
    RVA(0x00184630, 0x20)
    CString GetDownItemName() {
        return m_downItemName;
    }

    b32 HasFixedCenter() {
        return m_fixedCenter.m_x != UNINIT_FILL;
    }
    Coord GetFixedCenter() {
        return m_fixedCenter;
    }
    b32 IsSelectable() {
        return m_state == MENUSTATE_NORMAL || m_state == MENUSTATE_SELECTED;
    }

    RVA(0x00184650, 0xa)
    virtual void SetState(MenuItemState state) {
        m_state = state;
    }

    virtual b32 OnPageActivated();
    virtual b32 Update(u32 deltaMs);
    virtual b32 DrawAt(CRenderBuffer* target, i32 centerX, i32 centerY);
    virtual b32 Select(b32 playFocusSound);
    virtual b32 Deselect();
    virtual b32 Activate();

    RVA(0x00184660, 0x3)
    virtual b32 UsesStateAnimations() {
        return false;
    }

    b32 PostCommands();
    b32 HitTest(i32 screenX, i32 screenY);
    void SetCommandParam(i32 commandParam) {
        m_commandParam = commandParam;
    }
    void SetSecondaryCommandId(i32 secondaryCommandId) {
        m_secondaryCommandId = secondaryCommandId;
    }

    CGameWorld* m_world;
    CMenuTree* m_menuTree;
    CMenuPage* m_page;
    CString m_itemName;
    CString m_targetPageKey;
    i32 m_commandId;
    i32 m_secondaryCommandId;
    MenuItemFlags m_flags;
    MenuItemState m_state;
    CImageSet* m_stateFrames;

    POSITION m_listPosition;

    i32 m_commandParam;
    RECT m_hitRect;
    Coord m_fixedCenter;
    CString m_leftItemName;
    CString m_rightItemName;
    CString m_upItemName;
    CString m_downItemName;
};

inline CMenuItem::~CMenuItem() {
    Cleanup();
}

inline void CMenuItem::Reset() {
    m_menuTree = NULL;
    m_page = NULL;
    m_stateFrames = NULL;
    m_world = NULL;
    m_listPosition = NULL;
    m_hitRect.left = UNINIT_FILL;
    m_fixedCenter.m_x = UNINIT_FILL;
    m_leftItemName.Empty();
    m_rightItemName.Empty();
    m_upItemName.Empty();
    m_downItemName.Empty();
}

inline CMenuItem::CMenuItem() {
    Reset();
}

#endif // GRUNTZ_MENUITEM_H
