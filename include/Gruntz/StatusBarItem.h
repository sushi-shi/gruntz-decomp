#ifndef STATUSBARITEM_H
#define STATUSBARITEM_H

#include <rva.h>

#include <Enums.h>
#include <Globals.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SbiCommandId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/StatusBarItemKind.h>
#include <Gruntz/StatusBarTab.h>
#include <Ints.h>
#include <MakeRect.h>

#include <stddef.h>

class CStatusBarMgr;
class CGameWorld;

GZ_ENUM_CONST_BEGIN(StatusBarItemValue)
    SBI_DEFAULT = -1,
    SBI_REDRAW_FRAMES = 2
GZ_ENUM_CONST_END(StatusBarItemValue)

class CStatusBarItem {
public:
    CStatusBarItem();
    virtual ~CStatusBarItem();

    virtual b32 SerializeFields(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload);

    virtual b32 Setup(
        CStatusBarMgr* owner,
        CGameWorld* world,
        SbiCommandId cmd,
        StatusBarTab tab,
        RECT rc,
        const char* key,
        i32 frameIndex
    );
    virtual void Reset();

    RVA(0x00100600, 0x8)
    virtual b32 Refresh(i32) {
        return true;
    }

    RVA(0x00100510, 0x6)
    virtual b32 Render() {
        return true;
    }

    RVA(0x00100530, 0x5)
    virtual b32 OnClick(i32, i32, i32) {
        return false;
    }

    RVA(0x00100550, 0x5)
    virtual b32 OnDoubleClick(i32, i32, i32) {
        return false;
    }

    RVA(0x00100570, 0x5)
    virtual b32 OnPointerRelease(i32, i32, i32) {
        return false;
    }

    RVA(0x00100590, 0x5)
    virtual b32 OnPointerDrag(i32, i32, i32) {
        return false;
    }

    RVA(0x001005b0, 0x8)
    virtual void RequestRedraw() {
        m_redrawFrames = SBI_REDRAW_FRAMES;
    }

    SbiCommandId GetCommandId() const {
        return m_cmd;
    }

    StatusBarTab GetTab() const {
        return m_tab;
    }

    StatusBarItemKind GetKind() const {
        return m_kind;
    }

    b32 IsEnabled() const {
        return m_enabled;
    }

    const RECT& GetBounds() const {
        return m_rect;
    }

    void SetBounds(const RECT& rect) {
        m_rect = rect;
    }

    b32 ContainsPoint(i32 x, i32 y) const {
        return ::PtInRect(&m_rect, x, y);
    }

    void SetEnabled(b32 enabled) {
        m_enabled = enabled;
    }

    b32 m_enabled;
    StatusBarItemKind m_kind;
    SbiCommandId m_cmd;
    StatusBarTab m_tab;

    RECT m_rect;
    CGameWorld* m_world;
    i32 m_redrawFrames;
    CStatusBarMgr* m_owner;
};

RVA(0x001005d0, 0x17)
inline CStatusBarItem::CStatusBarItem() {
    SetEnabled(false);
    m_kind = SBI_KIND_BASE;
    m_world = NULL;
    m_redrawFrames = 0;
}

RVA(0x00100780, 0xb)
inline CStatusBarItem::~CStatusBarItem() {
    Reset();
}

RVA(0x00100660, 0x50)
inline b32 CStatusBarItem::Setup(
    CStatusBarMgr* owner,
    CGameWorld* world,
    SbiCommandId cmd,
    StatusBarTab tab,
    RECT rc,
    const char* key,
    i32 frameIndex
) {
    if (world == NULL || owner == NULL) {
        return false;
    }
    m_owner = owner;
    m_world = world;
    m_tab = tab;
    m_rect = rc;
    m_cmd = cmd;
    return true;
}

#endif // STATUSBARITEM_H
